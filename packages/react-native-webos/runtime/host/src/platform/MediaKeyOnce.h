#pragma once

#include <SDL3/SDL_events.h>

#include <chrono>

namespace rnwebos {

/// A media key of the keyboard can reach the app twice, as a key of its window
/// and as a button of the now playing panel: this lets the first of the two
/// through. Main thread only.
class MediaKeyOnce final {
 public:
  using Clock = std::chrono::steady_clock;

  /// True when `event` is a key the panel has just passed on.
  bool panelHad(const SDL_Event &event, Clock::time_point now = Clock::now());
  /// True when the button the panel passes on now is a key the window has just had.
  bool windowHad(Clock::time_point now = Clock::now());

 private:
  Clock::time_point window_{};
  Clock::time_point panel_{};
  SDL_Scancode dropped_{SDL_SCANCODE_UNKNOWN};
};

} // namespace rnwebos
