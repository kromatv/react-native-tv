#pragma once

#include "../render/ShaderCache.h"
#include "../views/PixelGeometry.h"
#include "SimulatedDisplay.h"
#include "TitleBar.h"

#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkPoint.h"
#include "include/core/SkSurface.h"
#include "include/gpu/ganesh/GrDirectContext.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_video.h>

#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>

namespace rnwebos {

class DesktopWindow;
struct WindowConfig;

/// The window, its OpenGL ES context or its Skia surface could not be made, which the message names.
class HostWindowError final : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

/// What the app's window is made from.
struct HostWindowRequest {
  std::string title;
  /// What the window asks for where the display does not decide.
  PixelSize size;
  /// Where Skia's compiled shaders are kept between runs.
  std::string shaderCacheDirectory;
  /// On a computer, the window among others the app opens in; full screen without it.
  const WindowConfig *window{nullptr};
  /// Where that window's place on the desktop is kept.
  std::string placeFile{};
};

/// The app's one window: an SDL window over the TV's graphics plane, its
/// OpenGL ES context, and the Skia surface that draws into it
/// (docs/reference/webos-window-input.md, section 15). In a simulator build,
/// the SimulatorScreen instead. Main thread only.
class HostWindow final {
 public:
  /// Throws HostWindowError when the window, the context or the Skia surface
  /// cannot be made.
  explicit HostWindow(const HostWindowRequest &request);
  ~HostWindow();

  HostWindow(const HostWindow &) = delete;
  HostWindow &operator=(const HostWindow &) = delete;

  /// The app's window while it is open, else null.
  static HostWindow *current();

  /// True when `event` was the window's own, such as the key for full screen.
  bool handleEvent(const SDL_Event &event);
  /// Whether it is one among others on a computer, and not the whole screen of a television.
  bool isOnDesktop() const;
  /// Which points of a window without borders, in its pixels, it is dragged by.
  void setGrip(std::function<bool(SkPoint point)> isGrip);
  /// The colors the app draws itself in, which its title bar on a computer goes with.
  void setColorScheme(ColorScheme scheme);
  /// Back on the app's first screen. True when the window stays open, as one on a desktop does.
  bool backAtRoot();

  /// The size of the drawing surface, in pixels.
  PixelSize size() const;
  /// Follows the window's size on the display, such as when a handheld is put
  /// in its dock. False when it did not change.
  bool followDisplay();
  /// The canvas of the frame being drawn.
  SkCanvas &canvas();
  GrDirectContext &gpu();
  SDL_Window *sdlWindow() const;

  /// Hands what was drawn to the GPU, without showing it.
  void flush();
  /// Sends what was drawn to the display, and waits for it where the display
  /// paces the swap.
  void present();

  /// Frees the GPU memory Skia keeps to draw the next frame faster, which it
  /// makes again when asked to draw: for an app the TV has hidden. Returns the
  /// bytes freed, by Skia's count.
  std::size_t releaseGpuMemory();

  /// Copies the last drawn frame, top row first, into `pixels`. False when
  /// the driver refuses the read.
  bool readPixels(SkBitmap &pixels);

  /// Opens or closes the window that shows the simulator's screen on this
  /// computer. False when it could not, and always on a TV.
  bool showSimulator(bool shown);
  bool isSimulatorShown() const;
  /// `event` with the pointer in the drawing surface's pixels.
  SDL_Event inSurfacePixels(const SDL_Event &event) const;

  /// The display's refresh rate in hertz, or 0 when SDL does not know it.
  float refreshRate() const;

 private:
  void openWindow(const HostWindowRequest &request);
  void createSurface();
  void wrapFramebuffer();

  SDL_Window *window_{nullptr};
  SDL_GLContext context_{nullptr};
  std::unique_ptr<SimulatedDisplay> simulator_;
#if RN_WEBOS_COMPUTER
  std::unique_ptr<DesktopWindow> desktop_;
#endif
  std::unique_ptr<ShaderCache> shaderCache_;
  sk_sp<GrDirectContext> gpu_;
  sk_sp<SkSurface> surface_;
  PixelSize size_;
};

} // namespace rnwebos
