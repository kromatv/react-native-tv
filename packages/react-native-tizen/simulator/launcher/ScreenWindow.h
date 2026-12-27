#pragma once

#include <Ecore.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>

#include <memory>

namespace rntizen::simulator {

/// A window of this computer that shows the simulated TV, and whose keyboard is
/// its remote. Closing it leaves the app running. Main thread only.
class ScreenWindow final {
 public:
  ScreenWindow() = default;
  ~ScreenWindow();

  ScreenWindow(const ScreenWindow &) = delete;
  ScreenWindow &operator=(const ScreenWindow &) = delete;

  /// Opens the window or brings it to the front. False on a computer with no display.
  bool show();
  void hide();

 private:
  struct WindowDeleter {
    void operator()(SDL_Window *window) const { SDL_DestroyWindow(window); }
  };
  struct RendererDeleter {
    void operator()(SDL_Renderer *renderer) const { SDL_DestroyRenderer(renderer); }
  };

  static Eina_Bool onTick(void *self);

  bool open();
  bool takeEvents();
  void draw();

  std::unique_ptr<SDL_Window, WindowDeleter> window_;
  std::unique_ptr<SDL_Renderer, RendererDeleter> renderer_;
  SDL_Texture *picture_{nullptr};
  Ecore_Timer *timer_{nullptr};
  unsigned drawnChanges_{0};
};

} // namespace rntizen::simulator
