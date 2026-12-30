#pragma once

#include "include/core/SkPoint.h"

#include <SDL3/SDL_events.h>

namespace rnwebos {

/// How far a wheel or a trackpad asks the content to move, positive to the right and down.
struct WheelTravel {
  /// A wheel counts notches, worth a distance in the app's own points. Fingers on a trackpad
  /// move the content under them, by pixels of the window.
  enum class Unit { Points, Pixels };

  SkVector distance{};
  Unit unit{Unit::Points};
  /// Whole notches of a wheel, far apart: the content glides over them. What comes in small
  /// steps is followed as it is.
  bool isNotched{false};
};

/// Has every wheel event told apart from now on, for `travelOf`.
void listenToWheels();

/// What `wheel` asks for, on this system (docs/reference/webos-window-input.md, section 9).
WheelTravel travelOf(const SDL_MouseWheelEvent &wheel);

} // namespace rnwebos
