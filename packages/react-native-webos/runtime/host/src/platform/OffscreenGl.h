#pragma once

#include "../views/PixelGeometry.h"

namespace rnwebos {

/// An OpenGL ES context with no window: the simulator's screen, which needs
/// neither a display nor a display server. Main thread only.
class OffscreenGl final {
 public:
  /// Makes the context current. Throws HostWindowError where the computer has
  /// no EGL that draws without a display.
  explicit OffscreenGl(PixelSize size);
  ~OffscreenGl();

  OffscreenGl(const OffscreenGl &) = delete;
  OffscreenGl &operator=(const OffscreenGl &) = delete;

  /// Waits until the GPU has drawn the frame, as a display's swap would.
  void finishFrame() const;

 private:
  void *display_{nullptr};
  void *surface_{nullptr};
  void *context_{nullptr};
};

} // namespace rnwebos
