#include "OffscreenGl.h"

#include "HostWindow.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>

#include <array>
#include <bit>
#include <format>

namespace rnwebos {

namespace {

HostWindowError eglError(const char *what) {
  return HostWindowError(std::format("{}: EGL error {:#x}", what, eglGetError()));
}

/// Mesa's display without a screen on Linux; elsewhere ANGLE's own display is one.
EGLDisplay displayWithoutScreen() {
#if defined(EGL_PLATFORM_SURFACELESS_MESA) && defined(__linux__)
  if (const auto getPlatformDisplay =
          std::bit_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
      getPlatformDisplay != nullptr) {
    return getPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
  }
#endif
  return eglGetDisplay(EGL_DEFAULT_DISPLAY);
}

EGLContext contextOf(EGLDisplay display, EGLConfig config) {
  for (const EGLint version : {3, 2}) {
    const std::array<EGLint, 3> attributes{EGL_CONTEXT_CLIENT_VERSION, version, EGL_NONE};
    if (const auto context = eglCreateContext(display, config, EGL_NO_CONTEXT, attributes.data()); context != EGL_NO_CONTEXT) {
      return context;
    }
  }
  throw eglError("Cannot make an OpenGL ES context");
}

} // namespace

OffscreenGl::OffscreenGl(PixelSize size) : display_(displayWithoutScreen()) {
  if (display_ == EGL_NO_DISPLAY || eglInitialize(display_, nullptr, nullptr) == EGL_FALSE) {
    throw eglError("Cannot draw without a display");
  }
  eglBindAPI(EGL_OPENGL_ES_API);
  constexpr std::array<EGLint, 13> kConfig{
      EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_RED_SIZE,   8,       EGL_GREEN_SIZE, 8,
      EGL_BLUE_SIZE,    8,               EGL_ALPHA_SIZE,      8,                  EGL_NONE};
  EGLConfig config = nullptr;
  if (EGLint count = 0; eglChooseConfig(display_, kConfig.data(), &config, 1, &count) == EGL_FALSE || count == 0) {
    throw eglError("No OpenGL ES configuration draws without a display");
  }
  const std::array<EGLint, 5> surfaceSize{EGL_WIDTH, size.width, EGL_HEIGHT, size.height, EGL_NONE};
  surface_ = eglCreatePbufferSurface(display_, config, surfaceSize.data());
  if (surface_ == EGL_NO_SURFACE) throw eglError("Cannot make the simulator's screen");
  context_ = contextOf(display_, config);
  if (eglMakeCurrent(display_, surface_, surface_, context_) == EGL_FALSE) {
    throw eglError("Cannot draw on the simulator's screen");
  }
}

OffscreenGl::~OffscreenGl() {
  eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  eglDestroyContext(display_, context_);
  eglDestroySurface(display_, surface_);
  eglTerminate(display_);
}

void OffscreenGl::finishFrame() const {
  glFinish();
}

} // namespace rnwebos
