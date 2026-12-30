#pragma once

#include "include/core/SkPoint.h"

#include <react/renderer/core/ReactPrimitives.h>

#include <chrono>

namespace rnwebos {

/// Makes one scroll of the many small moves of a wheel or a trackpad. Fingers never go straight:
/// each scroll keeps to the axis they follow, and to the view it moves, until they rest or turn.
class WheelScroll final {
 public:
  using Clock = std::chrono::steady_clock;

  /// The part of `moved` along the axis the fingers follow.
  SkVector follow(SkVector moved, Clock::time_point now);

  /// The view this scroll moves, or 0 before it found one.
  facebook::react::Tag view() const {
    return view_;
  }
  void hold(facebook::react::Tag view) {
    view_ = view;
  }

 private:
  /// What was covered along each axis, the last moves counting most.
  SkVector covered_{};
  bool isSideways_{false};
  facebook::react::Tag view_{0};
  Clock::time_point lastAt_{};
};

} // namespace rnwebos
