#pragma once

#include "../views/PixelGeometry.h"
#include "OffscreenGl.h"
#include "SimulatedDisplay.h"

#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>

#include <memory>
#include <string>

namespace rnwebos {

/// The screen of a simulated TV: an OpenGL ES context that needs no display,
/// and the SDL window its events come in on, which nobody sees until `show`
/// opens one on this computer. Main thread only.
class SimulatorScreen final : public SimulatedDisplay {
 public:
  /// The size `RN_WEBOS_SIMULATOR_SCREEN` names, such as `1280x720`, else `fallback`.
  static PixelSize sizeOr(PixelSize fallback);

  /// Throws HostWindowError when the context or the window cannot be made.
  SimulatorScreen(std::string title, PixelSize size);
  ~SimulatorScreen() override;

  SDL_Window *sdlWindow() const override;
  void present(SkSurface &frame) override;
  bool show() override;
  void hide() override;
  bool isShown() const override;
  SDL_Event inScreenPixels(SDL_Event event) const override;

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
