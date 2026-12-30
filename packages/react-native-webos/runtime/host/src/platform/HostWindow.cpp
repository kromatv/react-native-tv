#include "HostWindow.h"

#include "../logging/Log.h"
#include "AcbLibrary.h"
#include "WindowSurface.h"

#include "include/gpu/ganesh/gl/GrGLDirectContext.h"
#include "include/gpu/ganesh/gl/GrGLInterface.h"
#include "include/gpu/ganesh/gl/egl/GrGLMakeEGLInterface.h"

#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <SDL3/SDL.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <format>
#include <utility>

#if RN_WEBOS_COMPUTER
#include "DesktopWindow.h"
#elif RN_WEBOS_SIMULATOR
#include "SimulatorScreen.h"
#endif

namespace rnwebos {

namespace {

// OpenGL ES 3 where the TV has it, 2 everywhere
// (docs/reference/webos-window-input.md, section 11).
constexpr std::array<int, 2> kContextVersions{3, 2};

// What Skia frees once it went unused this long, checked after every frame,
// as Flutter does (docs/reference/skia-rendering.md, section 7).
constexpr std::chrono::seconds kUnusedFor{15};

// Room for 12 screens of pixels in Skia's cache of textures and render
// targets: Android's formula, which Flutter uses too (same section).
std::size_t resourceCacheLimit(PixelSize size) {
  return static_cast<std::size_t>(size.width) * static_cast<std::size_t>(size.height) * 12 * 4;
}

HostWindow *&openWindowOfApp() {
  static HostWindow *window = nullptr;
  return window;
}

HostWindowError sdlError(const char *what) {
  return HostWindowError(std::format("{}: {}", what, SDL_GetError()));
}

#if RN_WEBOS_COMPUTER
// With no window manager nobody makes the window full screen, so it is asked for at that size.
PixelSize displaySizeOr(PixelSize size) {
  SDL_Rect bounds;
  if (!SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &bounds)) return size;
  return {.width = bounds.w, .height = bounds.h};
}
#endif

const char *glString(unsigned int name) {
  const auto *text = glGetString(name);
  return text != nullptr ? reinterpret_cast<const char *>(text) : "unknown";
}

} // namespace

HostWindow::HostWindow(const HostWindowRequest &request)
    : shaderCache_(std::make_unique<ShaderCache>(request.shaderCacheDirectory)), size_(request.size) {
#if RN_WEBOS_SIMULATOR && !RN_WEBOS_COMPUTER
  size_ = SimulatorScreen::sizeOr(request.size);
  simulator_ = std::make_unique<SimulatorScreen>(request.title, size_);
#else
  openWindow(request);
#endif
  createSurface();
  openWindowOfApp() = this;
  log(LogLevel::Info,
      std::format(
          "Rendering with Skia on {} ({}), SDL {} driver, {}x{} at {:.2f} Hz",
          glString(GL_VERSION),
          glString(GL_RENDERER),
          SDL_GetCurrentVideoDriver(),
          size_.width,
          size_.height,
          refreshRate()));
}

void HostWindow::openWindow(const HostWindowRequest &request) {
  if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) throw sdlError("Cannot start SDL video");
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
  SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
  // On webOS 4 the compositor drops the window's alpha under an opaque region, which SDL sets over the
  // whole window unless it is transparent, and the video plane shows only through that alpha
  // (docs/reference/webos-window-input.md).
  SDL_WindowFlags flags = SDL_WINDOW_OPENGL;
#if RN_WEBOS_COMPUTER
  if (request.window != nullptr) desktop_ = std::make_unique<DesktopWindow>(*request.window, request.placeFile);
  flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY | (desktop_ ? desktop_->flags() : SDL_WINDOW_FULLSCREEN);
  size_ = desktop_ ? desktop_->size() : displaySizeOr(size_);
#else
  flags |= SDL_WINDOW_FULLSCREEN;
#endif
  if (acbApi() != nullptr) flags |= SDL_WINDOW_TRANSPARENT;
  for (const int version : kContextVersions) {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, version);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    window_ = SDL_CreateWindow(request.title.c_str(), size_.width, size_.height, flags);
    if (window_ == nullptr) continue;
    context_ = SDL_GL_CreateContext(window_);
    if (context_ != nullptr) break;
    SDL_DestroyWindow(window_);
    window_ = nullptr;
  }
  if (window_ == nullptr || context_ == nullptr) throw sdlError("Cannot open an OpenGL ES window");
  SDL_GL_SetSwapInterval(1);
#if RN_WEBOS_COMPUTER
  if (desktop_) desktop_->adopt(window_);
  // A window manager makes the window full screen in its own time.
  SDL_SyncWindow(window_);
#endif
  SDL_GetWindowSizeInPixels(window_, &size_.width, &size_.height);
}

HostWindow::~HostWindow() {
  openWindowOfApp() = nullptr;
  surface_.reset();
  if (gpu_) gpu_->abandonContext();
  gpu_.reset();
  if (simulator_) return;
#if RN_WEBOS_COMPUTER
  desktop_.reset();
#endif
  if (context_ != nullptr) SDL_GL_DestroyContext(context_);
  if (window_ != nullptr) SDL_DestroyWindow(window_);
  SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

void HostWindow::createSurface() {
  GrContextOptions options;
  options.fPersistentCache = shaderCache_.get();
  // Clips and paths without stencil buffers, which cost a TV's GPU memory
  // and time: Flutter's setting (docs/reference/skia-rendering.md, section 7).
  options.fAvoidStencilBuffers = true;
  gpu_ = GrDirectContexts::MakeGL(GrGLInterfaces::MakeEGL(), options);
  if (!gpu_) throw HostWindowError("Skia cannot use the window's OpenGL ES context");
  wrapFramebuffer();
}

void HostWindow::wrapFramebuffer() {
  gpu_->setResourceCacheLimit(resourceCacheLimit(size_));
  surface_ = windowSurface(*gpu_, size_);
  if (!surface_) throw HostWindowError("Skia cannot draw into the window's framebuffer");
}

bool HostWindow::handleEvent([[maybe_unused]] const SDL_Event &event) {
#if RN_WEBOS_COMPUTER
  if (desktop_) return desktop_->handleEvent(event);
#endif
  return false;
}

void HostWindow::setGrip([[maybe_unused]] std::function<bool(SkPoint point)> isGrip) {
#if RN_WEBOS_COMPUTER
  if (desktop_) desktop_->setGrip(std::move(isGrip));
#endif
}

void HostWindow::setColorScheme([[maybe_unused]] ColorScheme scheme) {
#if RN_WEBOS_COMPUTER
  if (desktop_) desktop_->setColorScheme(scheme);
#endif
}

bool HostWindow::backAtRoot() {
#if RN_WEBOS_COMPUTER
  if (desktop_) {
    desktop_->backAtRoot();
    return true;
  }
#endif
  return false;
}

HostWindow *HostWindow::current() {
  return openWindowOfApp();
}

PixelSize HostWindow::size() const {
  return size_;
}

bool HostWindow::followDisplay() {
  if (window_ == nullptr) return false;
  PixelSize size;
  SDL_GetWindowSizeInPixels(window_, &size.width, &size.height);
  if (size == size_ || size.width <= 0 || size.height <= 0) return false;
  size_ = size;
  // ANGLE gives the framebuffer the window's new size here, or else after the next swap, one picture
  // too late for a screen that stands still (docs/reference/windows-computer.md, section 2).
  eglWaitNative(EGL_CORE_NATIVE_ENGINE);
  surface_.reset();
  wrapFramebuffer();
  return true;
}

SkCanvas &HostWindow::canvas() {
  return *surface_->getCanvas();
}

GrDirectContext &HostWindow::gpu() {
  return *gpu_;
}

SDL_Window *HostWindow::sdlWindow() const {
  return simulator_ ? simulator_->sdlWindow() : window_;
}

void HostWindow::flush() {
#if RN_WEBOS_COMPUTER
  if (desktop_) desktop_->finishPicture(canvas(), size_);
#endif
  gpu_->flushAndSubmit(surface_.get());
}

void HostWindow::present() {
  flush();
  if (simulator_) {
    simulator_->present(*surface_);
  } else {
    SDL_GL_SwapWindow(window_);
  }
#if RN_WEBOS_COMPUTER
  if (desktop_) desktop_->show();
#endif
  gpu_->performDeferredCleanup(kUnusedFor);
}

std::size_t HostWindow::releaseGpuMemory() {
  std::size_t before = 0;
  std::size_t after = 0;
  gpu_->getResourceCacheUsage(nullptr, &before);
  gpu_->freeGpuResources();
  gpu_->getResourceCacheUsage(nullptr, &after);
  return before > after ? before - after : 0;
}

bool HostWindow::readPixels(SkBitmap &pixels) {
  if (!pixels.tryAllocPixels(SkImageInfo::Make(size_.width, size_.height, kRGBA_8888_SkColorType, kPremul_SkAlphaType))) {
    return false;
  }
  return surface_->readPixels(pixels, 0, 0);
}

bool HostWindow::showSimulator(bool shown) {
  if (!simulator_) return false;
  if (shown) return simulator_->show();
  simulator_->hide();
  return true;
}

bool HostWindow::isSimulatorShown() const {
  return simulator_ && simulator_->isShown();
}

bool HostWindow::isOnDesktop() const {
#if RN_WEBOS_COMPUTER
  return desktop_ != nullptr;
#else
  return false;
#endif
}

SDL_Event HostWindow::inSurfacePixels(const SDL_Event &event) const {
  if (simulator_) return simulator_->inScreenPixels(event);
  const float density = SDL_GetWindowPixelDensity(window_);
  if (density <= 0 || density == 1 || SDL_GetWindowFromEvent(&event) != window_) return event;
  SDL_Event scaled = event;
  switch (event.type) {
    case SDL_EVENT_MOUSE_MOTION:
      scaled.motion.x *= density;
      scaled.motion.y *= density;
      break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
      scaled.button.x *= density;
      scaled.button.y *= density;
      break;
    case SDL_EVENT_MOUSE_WHEEL:
      scaled.wheel.mouse_x *= density;
      scaled.wheel.mouse_y *= density;
      break;
    default:
      break;
  }
  return scaled;
}

float HostWindow::refreshRate() const {
  const auto *mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(sdlWindow()));
  return mode != nullptr ? mode->refresh_rate : 0;
}

} // namespace rnwebos
