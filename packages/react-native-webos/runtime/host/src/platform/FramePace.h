#pragma once

#include "MainLoop.h"

#include <SDL3/SDL_events.h>

#include <functional>

namespace rnwebos {

/// How often an app draws on a computer: at the display's rate while someone
/// uses it or a film plays, about 60 times a second once nobody touches it,
/// and once a second while its window is out of sight. Main thread only.
class FramePace final {
 public:
  using OutOfSight = std::function<bool()>;

  FramePace();
  explicit FramePace(OutOfSight outOfSight);
  ~FramePace();

  FramePace(const FramePace &) = delete;
  FramePace &operator=(const FramePace &) = delete;

  void handleEvent(const SDL_Event &event);

  /// The time between two frames, on a display that shows one every `refresh`.
  MainLoop::Clock::duration period(MainLoop::Clock::duration refresh, MainLoop::Clock::time_point now) const;

 private:
  const OutOfSight outOfSight_;
  MainLoop::Clock::time_point touched_{MainLoop::Clock::now()};
};

} // namespace rnwebos
