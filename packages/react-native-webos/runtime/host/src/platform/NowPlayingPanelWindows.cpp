#include "NowPlayingPanel.h"

#include "../logging/Log.h"
#include "../threading/MainThread.h"
#include "MainLoop.h"

#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>

#include <windows.h>

// Windows' BYTE and boolean are one type here, and its headers describe a reference to each.
#define ____FIReference_1_BYTE_INTERFACE_DEFINED__
#include <roapi.h>
#include <shcore.h>
#include <systemmediatransportcontrolsinterop.h>
#include <windows.media.h>
#include <windows.storage.streams.h>
#include <winstring.h>
#include <wrl/client.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <functional>
#include <optional>
#include <string>
#include <utility>

namespace rnwebos {

namespace {

namespace media = ABI::Windows::Media;
namespace streams = ABI::Windows::Storage::Streams;
using ABI::Windows::Foundation::ITypedEventHandler;
using ABI::Windows::Foundation::TimeSpan;
using Microsoft::WRL::ComPtr;

// Windows moves the position by itself only until the next one it is told.
constexpr std::chrono::seconds kPeriod{5};
constexpr double kTicks = 10'000'000;
constexpr double kSkipSeconds = 10;

std::wstring wide(const std::string &text) {
  const int length = static_cast<int>(text.size());
  std::wstring result(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, text.data(), length, nullptr, 0)), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, text.data(), length, result.data(), static_cast<int>(result.size()));
  return result;
}

/// A text in the form Windows' runtime takes it, for as long as this lives.
class RuntimeText final {
 public:
  explicit RuntimeText(std::wstring text) : text_(std::move(text)) {
    WindowsCreateStringReference(text_.c_str(), static_cast<UINT32>(text_.size()), &header_, &string_);
  }
  RuntimeText(const RuntimeText &) = delete;
  RuntimeText &operator=(const RuntimeText &) = delete;

  HSTRING get() const {
    return string_;
  }

 private:
  const std::wstring text_;
  HSTRING_HEADER header_{};
  HSTRING string_{nullptr};
};

TimeSpan timeOf(double seconds) {
  return {.Duration = static_cast<INT64>(seconds * kTicks)};
}

template <typename Interface>
ComPtr<Interface> factoryOf(const wchar_t *name) {
  ComPtr<Interface> factory;
  RoGetActivationFactory(RuntimeText(std::wstring(name)).get(), IID_PPV_ARGS(&factory));
  return factory;
}

/// Runs a function with the arguments of an event, on a thread of Windows'.
template <typename Sender, typename Arguments, typename ArgumentsInterface>
class EventHandler final : public ITypedEventHandler<Sender *, Arguments *> {
 public:
  using Run = std::function<void(ArgumentsInterface &arguments)>;

  explicit EventHandler(Run run) : run_(std::move(run)) {}
  virtual ~EventHandler() = default;

  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **object) override {
    using Handler = ITypedEventHandler<Sender *, Arguments *>;
    if (id != __uuidof(IUnknown) && id != __uuidof(IAgileObject) && id != __uuidof(Handler)) {
      *object = nullptr;
      return E_NOINTERFACE;
    }
    *object = this;
    AddRef();
    return S_OK;
  }
  ULONG STDMETHODCALLTYPE AddRef() override {
    return ++references_;
  }
  ULONG STDMETHODCALLTYPE Release() override {
    const ULONG left = --references_;
    if (left == 0) delete this;
    return left;
  }
  HRESULT STDMETHODCALLTYPE Invoke(media::ISystemMediaTransportControls *, ArgumentsInterface *arguments) override {
    run_(*arguments);
    return S_OK;
  }

 private:
  const Run run_;
  std::atomic<ULONG> references_{1};
};

using ButtonPressed =
    EventHandler<media::SystemMediaTransportControls, media::SystemMediaTransportControlsButtonPressedEventArgs,
                 media::ISystemMediaTransportControlsButtonPressedEventArgs>;
using PositionAsked =
    EventHandler<media::SystemMediaTransportControls, media::PlaybackPositionChangeRequestedEventArgs,
                 media::IPlaybackPositionChangeRequestedEventArgs>;

ComPtr<media::ISystemMediaTransportControls> controlsOfWindow() {
  int count = 0;
  SDL_Window **windows = SDL_GetWindows(&count);
  void *window = count > 0 ? SDL_GetPointerProperty(SDL_GetWindowProperties(windows[0]),
                                                    SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr)
                           : nullptr;
  SDL_free(windows);
  RoInitialize(RO_INIT_SINGLETHREADED);
  ComPtr<media::ISystemMediaTransportControls> controls;
  const auto interop =
      factoryOf<ISystemMediaTransportControlsInterop>(RuntimeClass_Windows_Media_SystemMediaTransportControls);
  if (interop) interop->GetForWindow(static_cast<HWND>(window), IID_PPV_ARGS(&controls));
  return controls;
}

ComPtr<streams::IRandomAccessStreamReference> pictureIn(const std::filesystem::path &file) {
  ComPtr<streams::IRandomAccessStreamReference> picture;
  ComPtr<streams::IRandomAccessStream> stream;
  const auto references = factoryOf<streams::IRandomAccessStreamReferenceStatics>(
      RuntimeClass_Windows_Storage_Streams_RandomAccessStreamReference);
  if (file.empty() || !references) return picture;
  constexpr DWORD kRead = 0;
  if (SUCCEEDED(CreateRandomAccessStreamOnFile(file.c_str(), kRead, IID_PPV_ARGS(&stream)))) {
    references->CreateFromStream(stream.Get(), &picture);
  }
  return picture;
}

/// The film beside the volume and in the quick settings.
class WindowsPanel final : public NowPlayingPanel {
 public:
  WindowsPanel(ComPtr<media::ISystemMediaTransportControls> controls, Buttons buttons);
  ~WindowsPanel() override;
  WindowsPanel(const WindowsPanel &) = delete;
  WindowsPanel &operator=(const WindowsPanel &) = delete;

  void show(const NowPlaying &film, const std::filesystem::path &artwork) override;
  void clear() override;

 private:
  void listen();
  void describe(const NowPlaying &film);
  void drawArtwork(const std::filesystem::path &artwork);
  void place() const;
  void tick();
  double position() const;

  const ComPtr<media::ISystemMediaTransportControls> controls_;
  ComPtr<media::ISystemMediaTransportControls2> timeline_;
  ComPtr<media::ISystemMediaTransportControlsDisplayUpdater> display_;
  const Buttons buttons_;
  EventRegistrationToken pressed_{};
  EventRegistrationToken moved_{};
  std::optional<NowPlaying> film_;
  std::chrono::steady_clock::time_point at_;
  std::filesystem::path artwork_;
  MainLoop::Id timer_{0};
};

WindowsPanel::WindowsPanel(ComPtr<media::ISystemMediaTransportControls> controls, Buttons buttons)
    : controls_(std::move(controls)), buttons_(std::move(buttons)) {
  controls_.As(&timeline_);
  controls_->get_DisplayUpdater(&display_);
  controls_->put_IsPlayEnabled(TRUE);
  controls_->put_IsPauseEnabled(TRUE);
  controls_->put_IsStopEnabled(TRUE);
  controls_->put_IsFastForwardEnabled(TRUE);
  controls_->put_IsRewindEnabled(TRUE);
  listen();
}

WindowsPanel::~WindowsPanel() {
  clear();
  controls_->remove_ButtonPressed(pressed_);
  if (timeline_) timeline_->remove_PlaybackPositionChangeRequested(moved_);
}

std::function<void()> actOf(const NowPlayingPanel::Buttons &buttons, media::SystemMediaTransportControlsButton button) {
  switch (button) {
    case media::SystemMediaTransportControlsButton_Play:
      return buttons.play;
    case media::SystemMediaTransportControlsButton_Pause:
    case media::SystemMediaTransportControlsButton_Stop:
      return buttons.pause;
    case media::SystemMediaTransportControlsButton_FastForward:
      return [seekBy = buttons.seekBy] { seekBy(kSkipSeconds); };
    case media::SystemMediaTransportControlsButton_Rewind:
      return [seekBy = buttons.seekBy] { seekBy(-kSkipSeconds); };
    default:
      return {};
  }
}

void WindowsPanel::listen() {
  ComPtr<ButtonPressed> pressed;
  pressed.Attach(new ButtonPressed([buttons = buttons_](auto &arguments) {
    media::SystemMediaTransportControlsButton button{};
    arguments.get_Button(&button);
    if (auto act = actOf(buttons, button)) runOnMainThread(std::move(act));
  }));
  controls_->add_ButtonPressed(pressed.Get(), &pressed_);
  if (!timeline_) return;
  ComPtr<PositionAsked> moved;
  moved.Attach(new PositionAsked([seekTo = buttons_.seekTo](auto &arguments) {
    TimeSpan asked{};
    arguments.get_RequestedPlaybackPosition(&asked);
    runOnMainThread([seekTo, asked] { seekTo(static_cast<double>(asked.Duration) / kTicks); });
  }));
  timeline_->add_PlaybackPositionChangeRequested(moved.Get(), &moved_);
}

void WindowsPanel::show(const NowPlaying &film, const std::filesystem::path &artwork) {
  film_ = film;
  at_ = std::chrono::steady_clock::now();
  controls_->put_IsEnabled(TRUE);
  controls_->put_PlaybackStatus(film.playing ? media::MediaPlaybackStatus_Playing : media::MediaPlaybackStatus_Paused);
  if (display_) {
    describe(film);
    drawArtwork(artwork);
    display_->Update();
  }
  tick();
}

void WindowsPanel::describe(const NowPlaying &film) {
  ComPtr<media::IVideoDisplayProperties> properties;
  display_->put_Type(media::MediaPlaybackType_Video);
  display_->get_VideoProperties(&properties);
  if (!properties) return;
  properties->put_Title(RuntimeText(wide(film.title)).get());
  properties->put_Subtitle(RuntimeText(wide(film.artist)).get());
}

void WindowsPanel::drawArtwork(const std::filesystem::path &artwork) {
  if (artwork == artwork_) return;
  artwork_ = artwork;
  display_->put_Thumbnail(pictureIn(artwork).Get());
}

double WindowsPanel::position() const {
  if (!film_->playing) return film_->position;
  const std::chrono::duration<double> since = std::chrono::steady_clock::now() - at_;
  return std::min(film_->duration, film_->position + since.count() * film_->rate);
}

void WindowsPanel::place() const {
  ComPtr<IInspectable> created;
  ComPtr<media::ISystemMediaTransportControlsTimelineProperties> times;
  RoActivateInstance(
      RuntimeText(std::wstring(RuntimeClass_Windows_Media_SystemMediaTransportControlsTimelineProperties)).get(), &created);
  if (!timeline_ || !created || FAILED(created.As(&times))) return;
  times->put_StartTime(timeOf(0));
  times->put_MinSeekTime(timeOf(0));
  times->put_EndTime(timeOf(film_->duration));
  times->put_MaxSeekTime(timeOf(film_->duration));
  times->put_Position(timeOf(position()));
  timeline_->put_PlaybackRate(film_->rate);
  timeline_->UpdateTimelineProperties(times.Get());
}

void WindowsPanel::tick() {
  MainLoop::get().removeTimer(std::exchange(timer_, 0));
  place();
  if (film_->playing) timer_ = MainLoop::get().addTimer(kPeriod, [this] { tick(); });
}

void WindowsPanel::clear() {
  MainLoop::get().removeTimer(std::exchange(timer_, 0));
  if (display_) {
    display_->ClearAll();
    display_->Update();
  }
  artwork_.clear();
  controls_->put_IsEnabled(FALSE);
}

} // namespace

std::unique_ptr<NowPlayingPanel> NowPlayingPanel::ofThisComputer(Buttons buttons) {
  auto controls = controlsOfWindow();
  if (!controls) {
    log(LogLevel::Info, "Windows does not show what plays");
    return nullptr;
  }
  return std::make_unique<WindowsPanel>(std::move(controls), std::move(buttons));
}

} // namespace rnwebos
