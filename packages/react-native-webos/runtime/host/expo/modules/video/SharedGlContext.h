#pragma once

#include <EGL/egl.h>

#include <memory>

namespace rnwebos::expo {

/// An OpenGL ES 3 context that sees the textures of the window's, for another
/// thread to draw with. It has no surface of its own.
class SharedGlContext final {
 public:
  /// A context beside the one current on this thread, or null when there is
  /// none or its driver cannot make one.
  static std::unique_ptr<SharedGlContext> ofThisThread();
  /// Takes over `context`, which is current on no thread.
  SharedGlContext(EGLDisplay display, EGLContext context);
  ~SharedGlContext();

  SharedGlContext(const SharedGlContext &) = delete;
  SharedGlContext &operator=(const SharedGlContext &) = delete;

  bool makeCurrent() const;
  /// Leaves the thread that made it current without a context.
  void release() const;

  /// A descriptor of the graphics card that draws, for its video decoder, or
  /// -1 where the driver does not say which one it is.
  int renderNode() const;

 private:
  const EGLDisplay display_;
  const EGLContext context_;
  const int renderNode_;
};

} // namespace rnwebos::expo
