#pragma once

#include "MainLoop.h"
#include "PictureControls.h"
#include "PicturePlace.h"

#include "include/core/SkImage.h"
#include "include/core/SkSurface.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_video.h>

#include <chrono>
#include <functional>
#include <optional>

namespace rnwebos {

/// A small window above the others that shows a film while its owner does
/// something else. It is dragged by its middle and resized by its corners, and
/// has buttons while the pointer is on it. It draws with the OpenGL of the
/// app's window, which has to be open. Main thread only.
class PictureWindow final {
 public:
  /// What the window asks of its film, and tells its owner. A button may close the window.
  struct Owner {
    std::function<PictureFilm()> film;
    std::function<void()> toggle;
    std::function<void()> close;
    std::function<void()> expand;
  };

  /// Opens for pictures as wide for their height as `picture`. Throws HostWindowError when it cannot.
  PictureWindow(PixelSize picture, Owner owner);
  ~PictureWindow();

  PictureWindow(const PictureWindow &) = delete;
  PictureWindow &operator=(const PictureWindow &) = delete;

  /// True when `event` was the open picture's, and not for the app's window.
  static bool takes(const SDL_Event &event);

  /// Shows `picture` from now on, and black for none.
  void show(sk_sp<SkImage> picture);
  void hide();

 private:
  using Clock = std::chrono::steady_clock;

  struct Drag {
    PictureGrip grip;
    PixelPoint from;
    PixelRect place;
  };

  static SDL_HitTestResult hitTest(SDL_Window *window, const SDL_Point *area, void *self);

  bool handleEvent(const SDL_Event &event);
  void pointerMoved();
  void pointerPressed(const SDL_MouseButtonEvent &press);
  void pointerReleased();
  void press(PictureButton button) const;
  void drag();
  /// Keeps the controls true to the pointer and the film for as long as the pointer is on the window.
  void follow();
  void leave();
  bool hasControls() const;
  PixelPoint inPixels(float x, float y) const;
  PixelRect place() const;
  PixelRect screen() const;
  float density() const;
  float scale() const;

  void draw();
  void paint(SkCanvas &canvas) const;
  void followSize();

  const Owner owner_;
  SDL_Window *window_{nullptr};
  PixelSize size_;
  sk_sp<SkSurface> surface_;
  sk_sp<SkImage> picture_;
  PixelPoint pointer_;
  PictureButton pressed_{PictureButton::None};
  std::optional<Drag> drag_;
  PixelPoint seen_;
  Clock::time_point movedAt_;
  bool isShown_{false};
  MainLoop::Id clock_{0};
};

} // namespace rnwebos
