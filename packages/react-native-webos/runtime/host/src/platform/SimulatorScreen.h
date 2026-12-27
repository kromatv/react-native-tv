#pragma once

#include "../views/PixelGeometry.h"
#include "OffscreenGl.h"

#include "include/core/SkSurface.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>

#include <memory>
#include <string>

namespace rnwebos {

/// The screen of a simulated TV: an OpenGL ES context that needs no display,
/// and the SDL window its events come in on, which nobody sees until `show`
/// opens one on this computer. Main thread only.
class SimulatorScreen final {
 public:
  /// The size `RN_WEBOS_SIMULATOR_SCREEN` names, such as `1280x720`, else `fallback`.
  static PixelSize sizeOr(PixelSize fallback);

  /// Throws HostWindowError when the context or the window cannot be made.
  SimulatorScreen(std::string title, PixelSize size);
  ~SimulatorScreen();

  SimulatorScreen(const SimulatorScreen &) = delete;
  SimulatorScreen &operator=(const SimulatorScreen &) = delete;

  /// The window SDL's events and text input belong to; another one after `show` and `hide`.
  SDL_Window *sdlWindow() const;

  /// Waits until the GPU has drawn `frame`, and shows it in the window that is open.
  void present(SkSurface &frame);

  /// Opens the window on this computer's display. False when it has none.
  bool show();
  void hide();
  bool isShown() const;

  /// `event` with the pointer's place in the open window turned into the screen's pixels.
  SDL_Event inScreenPixels(SDL_Event event) const;

 private:
  struct WindowDeleter {
    void operator()(SDL_Window *window) const { SDL_DestroyWindow(window); }
  };
  struct RendererDeleter {
    void operator()(SDL_Renderer *renderer) const { SDL_DestroyRenderer(renderer); }
  };

  void openHidden();
  bool openShown();
  void close();

  const std::string title_;
  const PixelSize size_;
  const OffscreenGl gl_;
  std::unique_ptr<SDL_Window, WindowDeleter> window_;
  std::unique_ptr<SDL_Renderer, RendererDeleter> renderer_;
  SDL_Texture *picture_{nullptr};
};

} // namespace rnwebos
