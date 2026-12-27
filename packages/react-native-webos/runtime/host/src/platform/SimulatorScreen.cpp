#include "SimulatorScreen.h"

#include "../logging/Log.h"
#include "HostWindow.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <format>
#include <utility>

namespace rnwebos {

namespace {

constexpr const char *kNoDisplay = "dummy";
constexpr const char *kDisplays = "cocoa,windows,x11";
// SDL's own OpenGL would take the thread's current context from Skia.
constexpr const char *kRenderers = "metal,direct3d11,software";

// Half the size of a small laptop's screen; its corner makes it larger.
constexpr PixelSize kWindow{.width = 1280, .height = 720};

HostWindowError sdlError(const char *what) {
  return HostWindowError(std::format("{}: {}", what, SDL_GetError()));
}

bool startVideo(const char *drivers) {
  SDL_SetHint(SDL_HINT_VIDEO_DRIVER, drivers);
  return SDL_InitSubSystem(SDL_INIT_VIDEO);
}

} // namespace

PixelSize SimulatorScreen::sizeOr(PixelSize fallback) {
  const char *named = std::getenv("RN_WEBOS_SIMULATOR_SCREEN");
  PixelSize size{};
  if (named == nullptr || std::sscanf(named, "%dx%d", &size.width, &size.height) != 2) return fallback;
  return size.width > 0 && size.height > 0 ? size : fallback;
}

SimulatorScreen::SimulatorScreen(std::string title, PixelSize size) : title_(std::move(title)), size_(size), gl_(size) {
  SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");
  openHidden();
}

SimulatorScreen::~SimulatorScreen() {
  close();
}

SDL_Window *SimulatorScreen::sdlWindow() const {
  return window_.get();
}

void SimulatorScreen::openHidden() {
  if (!startVideo(kNoDisplay)) throw sdlError("Cannot start SDL video");
  window_.reset(SDL_CreateWindow(title_.c_str(), size_.width, size_.height, 0));
  if (window_ == nullptr) throw sdlError("Cannot open SDL's window");
}

bool SimulatorScreen::openShown() {
  if (!startVideo(kDisplays)) return false;
  SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
  window_.reset(SDL_CreateWindow(
      title_.c_str(), kWindow.width, kWindow.height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY));
  if (window_ == nullptr) return false;
  const float ratio = static_cast<float>(size_.width) / static_cast<float>(size_.height);
  SDL_SetWindowAspectRatio(window_.get(), ratio, ratio);
  renderer_.reset(SDL_CreateRenderer(window_.get(), kRenderers));
  if (renderer_ == nullptr) return false;
  SDL_SetRenderLogicalPresentation(renderer_.get(), size_.width, size_.height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
  picture_ = SDL_CreateTexture(
      renderer_.get(), SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, size_.width, size_.height);
  if (picture_ == nullptr) return false;
  SDL_SetTextureBlendMode(picture_, SDL_BLENDMODE_NONE);
  SDL_RaiseWindow(window_.get());
  return true;
}

void SimulatorScreen::close() {
  picture_ = nullptr;
  renderer_.reset();
  window_.reset();
  SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool SimulatorScreen::show() {
  if (isShown()) {
    SDL_RaiseWindow(window_.get());
    return true;
  }
  close();
  if (openShown()) return true;
  log(LogLevel::Warning, std::format("Cannot show the simulator's window: {}", SDL_GetError()));
  hide();
  return false;
}

void SimulatorScreen::hide() {
  close();
  openHidden();
}

bool SimulatorScreen::isShown() const {
  return picture_ != nullptr;
}

void SimulatorScreen::present(SkSurface &frame) {
  void *pixels = nullptr;
  int rowBytes = 0;
  if (!isShown() || !SDL_LockTexture(picture_, nullptr, &pixels, &rowBytes)) {
    gl_.finishFrame();
    return;
  }
  const auto format = SkImageInfo::Make(size_.width, size_.height, kRGBA_8888_SkColorType, kPremul_SkAlphaType);
  frame.readPixels(format, pixels, static_cast<std::size_t>(rowBytes), 0, 0);
  SDL_UnlockTexture(picture_);
  SDL_RenderClear(renderer_.get());
  SDL_RenderTexture(renderer_.get(), picture_, nullptr, nullptr);
  SDL_RenderPresent(renderer_.get());
}

SDL_Event SimulatorScreen::inScreenPixels(SDL_Event event) const {
  if (isShown()) SDL_ConvertEventToRenderCoordinates(renderer_.get(), &event);
  return event;
}

} // namespace rnwebos
