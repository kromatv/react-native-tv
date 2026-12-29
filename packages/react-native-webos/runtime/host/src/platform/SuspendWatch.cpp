#include "SuspendWatch.h"

#include <ctime>
#include <utility>

namespace rnwebos {

namespace {

constexpr std::chrono::seconds kPeriod{1};
// The two clocks are read one after the other, so they never agree to the nanosecond.
constexpr std::chrono::milliseconds kShortestSleep{500};

std::chrono::nanoseconds read(clockid_t clock) {
  timespec time{};
  clock_gettime(clock, &time);
  return std::chrono::seconds(time.tv_sec) + std::chrono::nanoseconds(time.tv_nsec);
}

} // namespace

std::chrono::nanoseconds SuspendWatch::timeAsleep() {
  return read(CLOCK_BOOTTIME) - read(CLOCK_MONOTONIC);
}

SuspendWatch::SuspendWatch(std::function<void()> woke, Clock asleep)
    : woke_(std::move(woke)), asleep_(std::move(asleep)), seen_(asleep_()) {
  watch();
}

SuspendWatch::~SuspendWatch() {
  MainLoop::get().removeTimer(timer_);
}

void SuspendWatch::watch() {
  timer_ = MainLoop::get().addTimer(kPeriod, [this] {
    const auto asleep = asleep_();
    const bool slept = asleep - std::exchange(seen_, asleep) > kShortestSleep;
    watch();
    if (slept) woke_();
  });
}

} // namespace rnwebos
