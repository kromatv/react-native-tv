#pragma once

#include "../platform/MainLoop.h"

#include "include/core/SkPoint.h"

#include <chrono>
#include <functional>

namespace rnwebos {

/// Scrolls with a finger: once it moves past a short slack along one axis, the
/// content follows it on that axis, and glides to a stop when it lets go. A
/// finger that stays inside the slack is a press, which this leaves alone.
/// Main thread only.
class DragScroll final {
 public:
  using Clock = std::chrono::steady_clock;
  /// Scrolls what is under `from`, where the finger came down, by `delta` pixels; false when nothing moved.
  using Scroll = std::function<bool(SkPoint from, SkVector delta)>;

  explicit DragScroll(Scroll scroll);
  ~DragScroll();

  DragScroll(const DragScroll &) = delete;
  DragScroll &operator=(const DragScroll &) = delete;

  /// The finger comes down, which also stops a glide.
  void begin(SkPoint point, Clock::time_point now);
  /// It moves. True once it scrolls: the press it started is over.
  bool move(SkPoint point, Clock::time_point now);
  /// It lets go. True when it was scrolling.
  bool end(Clock::time_point now);
  void cancel();

  bool isScrolling() const;

 private:
  enum class State { Idle, Pressed, Scrolling };

  void glide();
  void stopGlide();
  SkVector alongAxis(SkVector delta) const;

  const Scroll scroll_;
  State state_{State::Idle};
  bool isHorizontal_{false};
  SkPoint start_{};
  SkPoint last_{};
  Clock::time_point lastAt_{};
  /// Pixels a second, smoothed over the last moves.
  SkVector speed_{};
  Clock::time_point glideAt_{};
  MainLoop::Id glideTimer_{0};
};

} // namespace rnwebos
