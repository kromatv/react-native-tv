#include "MpvPlayer.h"

#include "MpvFrames.h"
#include "PlayerLog.h"

#include "threading/MainThread.h"

#include <SDL3/SDL_hints.h>

#include <unistd.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cstdlib>
#include <format>
#include <string_view>
#include <vector>

#if RN_WEBOS_COMPUTER
#include "MpvGlFrames.h"
#include "network/PackagedRoots.h"
#endif

namespace rnwebos::expo {

namespace {

struct Option {
  const char *name;
  const char *value;
};

constexpr std::array kOptions{
    Option{"vo", "libmpv"},
    Option{"hwdec", "no"},
    Option{"idle", "yes"},
    Option{"pause", "yes"},
    Option{"keep-open", "yes"},
    Option{"keep-open-pause", "no"},
    Option{"keepaspect", "no"},
    Option{"sid", "no"},
    Option{"sub-auto", "no"},
    Option{"audio-file-auto", "no"},
    Option{"audio-display", "no"},
    Option{"audio-fallback-to-null", "yes"},
    Option{"ytdl", "no"},
    Option{"load-scripts", "no"},
    Option{"osd-level", "0"},
    Option{"cache-secs", "30"},
    // FFmpeg joins a playlist with no end near its last segment, whatever the playlist asks for.
    Option{"demuxer-lavf-o", "prefer_x_start=1"},
    Option{"tls-verify", "yes"},
};

// ALSA complains on stderr at every load where the computer has no sound card.
bool hasSound() {
#if defined(__APPLE__) || defined(_WIN32) || RN_WEBOS_COMPUTER
  return true;
#else
  return access("/dev/snd", F_OK) == 0 || std::getenv("PULSE_SERVER") != nullptr;
#endif
}

// FFmpeg reads `http_proxy` alone, whatever the scheme.
std::string proxyFor(std::string_view uri) {
  if (!uri.starts_with("https://")) return {};
  for (const char *name : {"https_proxy", "HTTPS_PROXY"}) {
    if (const char *proxy = std::getenv(name)) return proxy;
  }
  return {};
}

#if RN_WEBOS_COMPUTER
// Under the 30 s read ahead: a connection that died while the computer slept is replaced before the picture stops.
constexpr const char *kNetworkTimeoutSeconds = "15";

bool takesHeader(std::string_view /*header*/) {
  return true;
}
#else
bool takesHeader(std::string_view header) {
  constexpr std::array<std::string_view, 3> kTaken{"user-agent", "cookie", "referer"};
  std::string name(header);
  std::ranges::transform(name, name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return std::ranges::find(kTaken, name) != kTaken.end();
}
#endif

} // namespace

struct MpvPlayer::Wakeup : std::enable_shared_from_this<Wakeup> {
  explicit Wakeup(MpvPlayer *owner) : player(owner) {}

  MpvPlayer *const player;
  std::atomic<bool> asked{false};
};

struct MpvPlayer::Observed {
  Topic topic;
  const char *name;
  mpv::Format format;

  static constexpr auto all() {
    using enum mpv::Format;
    return std::array{
        Observed{Position, "time-pos", Double},
        Observed{Duration, "duration", Double},
        Observed{Buffered, "demuxer-cache-time", Double},
        Observed{Buffering, "paused-for-cache", Flag},
        Observed{AtEnd, "eof-reached", Flag}};
  }
};

std::unique_ptr<MpvPlayer> MpvPlayer::make(PlayerBackendListener &listener, int number) {
  const auto *api = mpv::api();
  if (api == nullptr) {
    playerLog(number, "libmpv does not load: " + mpv::loadProblem(), LogLevel::Warning);
    return nullptr;
  }
  auto *handle = api->create();
  if (handle == nullptr) {
    playerLog(number, "libmpv makes no player", LogLevel::Warning);
    return nullptr;
  }
  for (const auto &option : kOptions) api->setOptionString(handle, option.name, option.value);
  if (!hasSound()) api->setOptionString(handle, "ao", "null");
#if RN_WEBOS_COMPUTER
  api->setOptionString(handle, "network-timeout", kNetworkTimeoutSeconds);
  // The sound server shows these, and mpv's own title is the address of the stream with its token.
  if (const char *name = SDL_GetHint(SDL_HINT_APP_NAME)) {
    api->setOptionString(handle, "audio-client-name", name);
    api->setOptionString(handle, "title", name);
  }
  if (const auto roots = trustedRootsFile(); !roots.empty()) api->setOptionString(handle, "tls-ca-file", roots.c_str());
#endif
  if (const int result = api->initialize(handle); result < 0) {
    playerLog(number, std::string("libmpv does not start: ") + api->errorString(result), LogLevel::Warning);
    api->terminateDestroy(handle);
    return nullptr;
  }
  auto player = std::unique_ptr<MpvPlayer>(new MpvPlayer(*api, handle, listener, number));
  return player->frames_ != nullptr ? std::move(player) : nullptr;
}

MpvPlayer::MpvPlayer(const mpv::Api &api, mpv::Handle *player, PlayerBackendListener &listener, int number)
    : api_(api),
      player_(player),
      listener_(listener),
      number_(number),
      wakeup_(std::make_shared<Wakeup>(this)),
      frames_(makePictures()) {
  for (const auto &property : Observed::all()) api_.observeProperty(player_, property.topic, property.name, property.format);
  api_.requestLogMessages(player_, "error");
  api_.setWakeupCallback(
      player_,
      [](void *context) {
        auto *wakeup = static_cast<Wakeup *>(context);
        if (wakeup->asked.exchange(true)) return;
        runOnMainThread([open = wakeup->weak_from_this()] {
          const auto alive = open.lock();
          if (alive == nullptr) return;
          alive->asked = false;
          alive->player->drain();
        });
      },
      wakeup_.get());
}

MpvPlayer::~MpvPlayer() {
  api_.setWakeupCallback(player_, nullptr, nullptr);
  frames_.reset();
  api_.terminateDestroy(player_);
}

std::unique_ptr<MpvPictures> MpvPlayer::makePictures() {
  const auto show = [this](sk_sp<SkImage> picture) {
    const auto &video = file_.media.video;
    if (loaded_) plane_.setFrame({.width = video.width, .height = video.height}, std::move(picture));
  };
#if RN_WEBOS_COMPUTER
  if (auto frames = MpvGlFrames::of(api_, player_, show)) {
    command(Nothing, {"set", "hwdec", "auto-safe"});
    return frames;
  }
  playerLog(number_, "the graphics card does not draw the video, the processor does", LogLevel::Warning);
#endif
  return MpvFrames::of(api_, player_, show);
}

VideoPlane &MpvPlayer::plane() {
  return plane_;
}

void MpvPlayer::command(std::uint64_t reply, std::initializer_list<const char *> words) {
  std::vector terminated(words);
  terminated.push_back(nullptr);
  api_.commandAsync(player_, reply, terminated.data());
}

void MpvPlayer::set(std::uint64_t reply, const char *name, bool value) {
  int flag = value ? 1 : 0;
  api_.setPropertyAsync(player_, reply, name, mpv::Format::Flag, &flag);
}

void MpvPlayer::set(std::uint64_t reply, const char *name, double value) {
  api_.setPropertyAsync(player_, reply, name, mpv::Format::Double, &value);
}

void MpvPlayer::sendHeaders(const SourceHeaders &headers) {
  command(Nothing, {"change-list", "http-header-fields", "clr", ""});
  for (const auto &[name, value] : headers) {
    if (takesHeader(name)) {
      command(Nothing, {"change-list", "http-header-fields", "append", std::format("{}: {}", name, value).c_str()});
    } else {
      playerLog(
          number_,
          std::format("header {} dropped: the TV's player takes only User-Agent, Cookie and Referer", name),
          LogLevel::Warning);
    }
  }
}

void MpvPlayer::load(const MediaSource &source) {
  unload();
  sendHeaders(source.headers);
  command(Nothing, {"set", "http-proxy", proxyFor(source.uri).c_str()});
  command(Load + load_, {"loadfile", source.uri.c_str(), "replace"});
}

void MpvPlayer::unload() {
  ++load_;
  clock_.cancel();
  current_ = false;
  loaded_ = false;
  playing_ = false;
  seeking_ = false;
  atEnd_ = false;
  position_ = 0;
  buffered_ = 0;
  file_ = {};
  frames_->setSize({});
  plane_.setFrame({}, nullptr);
  set(Nothing, "pause", true);
  command(Nothing, {"stop"});
}

void MpvPlayer::play() {
  if (!loaded_ || playing_) return;
  playing_ = true;
  set(Playing, "pause", false);
  startClock();
}

void MpvPlayer::pause() {
  if (!loaded_ || !playing_) return;
  playing_ = false;
  clock_.cancel();
  set(Paused, "pause", true);
}

void MpvPlayer::seek(double seconds) {
  if (!loaded_) return;
  seeking_ = true;
  clock_.cancel();
  const auto target = std::clamp(seconds, 0.0, std::max(0.0, file_.media.duration));
  command(SeekAccepted, {"seek", decimal(target).c_str(), "absolute"});
}

void MpvPlayer::setRate(double rate) {
  set(Nothing, "speed", rate);
}

void MpvPlayer::setVolume(double volume) {
  set(Nothing, "volume", volume * 100);
}

void MpvPlayer::selectTrack(TrackKind kind, int index) {
  if (!loaded_) return;
  const bool isAudio = kind == TrackKind::Audio;
  const auto &ids = isAudio ? file_.audioIds : file_.textIds;
  const char *name = isAudio ? "aid" : "sid";
  if (index < 0) {
    command(Nothing, {"set", name, "no"});
  } else if (index < static_cast<int>(ids.size())) {
    (isAudio ? file_.media.audioTrack : file_.media.textTrack) = index;
    command(isAudio ? AudioTrack : TextTrack, {"set", name, ids[static_cast<std::size_t>(index)].c_str()});
  }
}

void MpvPlayer::setForeground(bool /*foreground*/) {
  // The simulator shows one app: nothing else asks for its decoder.
}

} // namespace rnwebos::expo
