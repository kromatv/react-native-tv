#include "WheelScroll.h"

#include <cmath>

namespace rnwebos {

namespace {

constexpr auto kRest = std::chrono::milliseconds(200);
// What is left of a move once the next one comes.
constexpr float kMemory = 0.8F;

} // namespace

SkVector WheelScroll::follow(SkVector moved, Clock::time_point now) {
  if (now - lastAt_ > kRest) {
    covered_ = {};
    view_ = 0;
  }
  lastAt_ = now;
  covered_ = {covered_.x() * kMemory + std::abs(moved.x()), covered_.y() * kMemory + std::abs(moved.y())};
  const bool isSideways = covered_.x() > covered_.y();
  if (isSideways != isSideways_) view_ = 0;
  isSideways_ = isSideways;
  return isSideways ? SkVector{moved.x(), 0} : SkVector{0, moved.y()};
}

} // namespace rnwebos
