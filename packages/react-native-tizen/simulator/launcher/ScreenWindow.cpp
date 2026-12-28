#include "ScreenWindow.h"

#include "KeyboardRemote.h"
#include "Log.h"

#include <simulator_screen.h>

#include <SDL3/SDL.h>

#include <cstdint>
#include <string>

namespace rntizen::simulator {

namespace {

constexpr const char *kTitle = "Samsung TV";
constexpr const char *kDisplays = "cocoa,windows,x11";
constexpr const char *kRenderers = "metal,direct3d11,software";
constexpr double kTickSeconds = 1.0 / 60;

// Half the size of a small laptop's screen; its corner makes it larger.
constexpr SimulatorSize kWindow{.width = 1280, .height = 720};

} // namespace

ScreenWindow::~ScreenWindow() {
  hide();
}

bool ScreenWindow::open() {
  SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");
  SDL_SetHint(SDL_HINT_VIDEO_DRIVER, kDisplays);
  SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
  if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) return false;
  const auto screen = simulatorScreenSize();
  window_.reset(SDL_CreateWindow(
      kTitle, kWindow.width, kWindow.height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY));
  if (window_ == nullptr) return false;
  const float ratio = static_cast<float>(screen.width) / static_cast<float>(screen.height);
  SDL_SetWindowAspectRatio(window_.get(), ratio, ratio);
  renderer_.reset(SDL_CreateRenderer(window_.get(), kRenderers));
  if (renderer_ == nullptr) return false;
  SDL_SetRenderLogicalPresentation(renderer_.get(), screen.width, screen.height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
  picture_ = SDL_CreateTexture(
      renderer_.get(), SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, screen.width, screen.height);
  return picture_ != nullptr;
}

bool ScreenWindow::show() {
  if (window_ == nullptr && !open()) {
    logWarning(std::string("Cannot show the simulator's window: ") + SDL_GetError());
    hide();
    return false;
  }
  SDL_RaiseWindow(window_.get());
  SDL_StartTextInput(window_.get());
  simulatorScreenWatch(true);
  if (timer_ == nullptr) timer_ = ecore_timer_add(kTickSeconds, onTick, this);
  draw();
  return true;
}

void ScreenWindow::hide() {
  simulatorScreenWatch(false);
  if (timer_ != nullptr) ecore_timer_del(timer_);
  timer_ = nullptr;
  picture_ = nullptr;
  renderer_.reset();
  window_.reset();
  SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

Eina_Bool ScreenWindow::onTick(void *self) {
  auto &screen = *static_cast<ScreenWindow *>(self);
  if (!screen.takeEvents()) {
    screen.timer_ = nullptr;
    screen.hide();
    return ECORE_CALLBACK_CANCEL;
  }
  if (simulatorScreenChanges() != screen.drawnChanges_) screen.draw();
  return ECORE_CALLBACK_RENEW;
}

bool ScreenWindow::takeEvents() {
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) return false;
    if (event.type == SDL_EVENT_WINDOW_EXPOSED || event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) draw();
    sendAsRemote(event);
  }
  return true;
}

void ScreenWindow::draw() {
  void *pixels = nullptr;
  int rowBytes = 0;
  drawnChanges_ = simulatorScreenChanges();
  if (!SDL_LockTexture(picture_, nullptr, &pixels, &rowBytes)) return;
  simulatorScreenDraw(static_cast<std::uint32_t *>(pixels), rowBytes / static_cast<int>(sizeof(std::uint32_t)));
  SDL_UnlockTexture(picture_);
  SDL_RenderClear(renderer_.get());
  SDL_RenderTexture(renderer_.get(), picture_, nullptr, nullptr);
  SDL_RenderPresent(renderer_.get());
}

} // namespace rntizen::simulator
