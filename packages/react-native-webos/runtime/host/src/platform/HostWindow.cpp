#include "HostWindow.h"

#include "../logging/Log.h"
#include "AcbLibrary.h"

#include "include/core/SkColorSpace.h"
#include "include/gpu/ganesh/GrBackendSurface.h"
#include "include/gpu/ganesh/SkSurfaceGanesh.h"
#include "include/gpu/ganesh/gl/GrGLBackendSurface.h"
#include "include/gpu/ganesh/gl/GrGLDirectContext.h"
#include "include/gpu/ganesh/gl/GrGLInterface.h"
#include "include/gpu/ganesh/gl/egl/GrGLMakeEGLInterface.h"

#include <GLES2/gl2.h>
#include <SDL3/SDL.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <format>

#if RN_WEBOS_SIMULATOR && !RN_WEBOS_LINUX
#include "SimulatorScreen.h"
#endif

namespace rnwebos {

namespace {

constexpr unsigned int kRgba8 = 0x8058;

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

#if RN_WEBOS_LINUX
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

HostWindow::HostWindow(const std::string &title, PixelSize size, const std::string &shaderCacheDirectory)
    : shaderCache_(std::make_unique<ShaderCache>(shaderCacheDirectory)), size_(size) {
#if RN_WEBOS_SIMULATOR && !RN_WEBOS_LINUX
  size_ = SimulatorScreen::sizeOr(size);
  simulator_ = std::make_unique<SimulatorScreen>(title, size_);
#else
  openWindow(title);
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

void HostWindow::openWindow(const std::string &title) {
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
  SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN;
  if (acbApi() != nullptr) flags |= SDL_WINDOW_TRANSPARENT;
#if RN_WEBOS_LINUX
  flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
  size_ = displaySizeOr(size_);
#endif
  for (const int version : kContextVersions) {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, version);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    window_ = SDL_CreateWindow(title.c_str(), size_.width, size_.height, flags);
    if (window_ == nullptr) continue;
    context_ = SDL_GL_CreateContext(window_);
    if (context_ != nullptr) break;
    SDL_DestroyWindow(window_);
    window_ = nullptr;
  }
  if (window_ == nullptr || context_ == nullptr) throw sdlError("Cannot open an OpenGL ES window");
  SDL_GL_SetSwapInterval(1);
#if RN_WEBOS_LINUX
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
  const GrGLFramebufferInfo framebuffer{.fFBOID = 0, .fFormat = kRgba8};
  const auto target = GrBackendRenderTargets::MakeGL(size_.width, size_.height, 0, 0, framebuffer);
  surface_ = SkSurfaces::WrapBackendRenderTarget(
      gpu_.get(), target, kBottomLeft_GrSurfaceOrigin, kRGBA_8888_SkColorType, SkColorSpace::MakeSRGB(), nullptr);
  if (!surface_) throw HostWindowError("Skia cannot draw into the window's framebuffer");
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
  gpu_->flushAndSubmit(surface_.get());
}

void HostWindow::present() {
  flush();
  if (simulator_) {
    simulator_->present(*surface_);
  } else {
    SDL_GL_SwapWindow(window_);
  }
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

SDL_Event HostWindow::inSurfacePixels(const SDL_Event &event) const {
  if (simulator_) return simulator_->inScreenPixels(event);
  const float density = SDL_GetWindowPixelDensity(window_);
  if (density <= 0 || density == 1) return event;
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
