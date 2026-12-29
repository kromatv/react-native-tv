#include "SharedGlContext.h"

#include <EGL/eglext.h>

#include <fcntl.h>
#include <unistd.h>

#include <array>
#include <bit>

namespace rnwebos::expo {

namespace {

EGLConfig configOf(EGLDisplay display, EGLContext context) {
  EGLint id = 0;
  eglQueryContext(display, context, EGL_CONFIG_ID, &id);
  const std::array<EGLint, 3> wanted{EGL_CONFIG_ID, id, EGL_NONE};
  EGLConfig config = nullptr;
  EGLint count = 0;
  eglChooseConfig(display, wanted.data(), &config, 1, &count);
  return count > 0 ? config : nullptr;
}

#if defined(__linux__)
int openRenderNode(EGLDisplay display) {
  const auto queryDisplay = std::bit_cast<PFNEGLQUERYDISPLAYATTRIBEXTPROC>(eglGetProcAddress("eglQueryDisplayAttribEXT"));
  const auto queryDevice = std::bit_cast<PFNEGLQUERYDEVICESTRINGEXTPROC>(eglGetProcAddress("eglQueryDeviceStringEXT"));
  EGLAttrib device = 0;
  if (queryDisplay == nullptr || queryDevice == nullptr || queryDisplay(display, EGL_DEVICE_EXT, &device) == EGL_FALSE) return -1;
  const char *path = queryDevice(std::bit_cast<EGLDeviceEXT>(device), EGL_DRM_RENDER_NODE_FILE_EXT);
  return path != nullptr ? open(path, O_RDWR | O_CLOEXEC) : -1;
}
#else
// A decoder elsewhere finds the graphics card from the display itself.
int openRenderNode(EGLDisplay /*display*/) {
  return -1;
}
#endif

} // namespace

std::unique_ptr<SharedGlContext> SharedGlContext::ofThisThread() {
  const auto display = eglGetCurrentDisplay();
  const auto window = eglGetCurrentContext();
  if (display == EGL_NO_DISPLAY || window == EGL_NO_CONTEXT) return nullptr;
  constexpr std::array<EGLint, 3> kVersion{EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
  const auto context = eglCreateContext(display, configOf(display, window), window, kVersion.data());
  if (context == EGL_NO_CONTEXT) return nullptr;
  return std::make_unique<SharedGlContext>(display, context);
}

SharedGlContext::SharedGlContext(EGLDisplay display, EGLContext context)
    : display_(display), context_(context), renderNode_(openRenderNode(display)) {}

SharedGlContext::~SharedGlContext() {
  if (renderNode_ >= 0) close(renderNode_);
  eglDestroyContext(display_, context_);
}

bool SharedGlContext::makeCurrent() const {
  eglBindAPI(EGL_OPENGL_ES_API);
  return eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, context_) == EGL_TRUE;
}

void SharedGlContext::release() const {
  eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  eglReleaseThread();
}

int SharedGlContext::renderNode() const {
  return renderNode_;
}

} // namespace rnwebos::expo
