#pragma once

#include "include/core/SkSurface.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_video.h>

namespace rnwebos {

/// What HostWindow asks of a simulated TV's display. A TV's runtime is linked
/// without the SimulatorScreen that answers. Main thread only.
class SimulatedDisplay {
 public:
  SimulatedDisplay() = default;
  virtual ~SimulatedDisplay() = default;

  SimulatedDisplay(const SimulatedDisplay &) = delete;
  SimulatedDisplay &operator=(const SimulatedDisplay &) = delete;

  /// The window SDL's events and text input belong to; another one after `show` and `hide`.
  virtual SDL_Window *sdlWindow() const = 0;

  /// Waits until the GPU has drawn `frame`, and shows it in the window that is open.
  virtual void present(SkSurface &frame) = 0;

  /// Opens the window on this computer's display. False when it has none.
  virtual bool show() = 0;
  virtual void hide() = 0;
  virtual bool isShown() const = 0;

  /// `event` with the pointer's place in the open window turned into the screen's pixels.
  virtual SDL_Event inScreenPixels(SDL_Event event) const = 0;
};

} // namespace rnwebos
