#include "DragScroll.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rnwebos {

namespace {

using Seconds = std::chrono::duration<double>;

// Pixels a finger may wander and still press.
constexpr float kSlack = 12;
constexpr std::chrono::milliseconds kGlideStep{8};
// The share of its speed a glide keeps after a second: about what a phone's lists keep.
constexpr double kKeptAfterASecond = 0.03;
constexpr float kSlowest = 40;
// A finger that rested this long before it let go does not throw the content.
constexpr std::chrono::milliseconds kRested{80};
constexpr float kNewestShare = 0.6F;

} // namespace

DragScroll::DragScroll(Scroll scroll) : scroll_(std::move(scroll)) {}

DragScroll::~DragScroll() {
  stopGlide();
}

void DragScroll::begin(SkPoint point, Clock::time_point now) {
  stopGlide();
  state_ = State::Pressed;
  start_ = point;
  last_ = point;
  lastAt_ = now;
  speed_ = {0, 0};
}

bool DragScroll::move(SkPoint point, Clock::time_point now) {
  if (state_ == State::Idle) return false;
  if (state_ == State::Pressed) {
    const auto travelled = point - start_;
    if (travelled.length() < kSlack) return false;
    isHorizontal_ = std::abs(travelled.x()) > std::abs(travelled.y());
    state_ = State::Scrolling;
  }
  const auto delta = alongAxis(last_ - point);
  const auto elapsed = Seconds(now - lastAt_).count();
  if (elapsed > 0) {
    const auto newest = delta * static_cast<float>(1 / elapsed);
    speed_ = speed_ * (1 - kNewestShare) + newest * kNewestShare;
  }
  last_ = point;
  lastAt_ = now;
  scroll_(start_, delta);
  return true;
}

bool DragScroll::end(Clock::time_point now) {
  if (const bool wasScrolling = std::exchange(state_, State::Idle) == State::Scrolling;
      !wasScrolling || now - lastAt_ > kRested) {
    return wasScrolling;
  }
  glideAt_ = now;
  glideTimer_ = MainLoop::get().addTimer(kGlideStep, [this] { glide(); });
  return true;
}

void DragScroll::cancel() {
  stopGlide();
  state_ = State::Idle;
}

bool DragScroll::isScrolling() const {
  return state_ == State::Scrolling;
}

void DragScroll::glide() {
  glideTimer_ = 0;
  const auto now = Clock::now();
  const auto elapsed = Seconds(now - std::exchange(glideAt_, now)).count();
  const bool moved = scroll_(start_, speed_ * static_cast<float>(elapsed));
  speed_ = speed_ * static_cast<float>(std::pow(kKeptAfterASecond, elapsed));
  if (!moved || speed_.length() < kSlowest) return;
  glideTimer_ = MainLoop::get().addTimer(kGlideStep, [this] { glide(); });
}

void DragScroll::stopGlide() {
  if (glideTimer_ != 0) MainLoop::get().removeTimer(std::exchange(glideTimer_, 0));
}

SkVector DragScroll::alongAxis(SkVector delta) const {
  return isHorizontal_ ? SkVector{delta.x(), 0} : SkVector{0, delta.y()};
}

} // namespace rnwebos
