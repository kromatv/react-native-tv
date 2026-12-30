#include "SuspendWatch.h"

#if defined(_WIN32)
#include <windows.h>
#else
#include <ctime>
#endif

#include <utility>

namespace rnwebos {

namespace {

constexpr std::chrono::seconds kPeriod{1};
// The two clocks are read one after the other, so they never agree to the nanosecond.
constexpr std::chrono::milliseconds kShortestSleep{500};

#if defined(_WIN32)
std::chrono::nanoseconds sinceStart() {
  return std::chrono::milliseconds(GetTickCount64());
}

std::chrono::nanoseconds awakeSinceStart() {
  constexpr std::int64_t kNanosecondsPerTick = 100;
  ULONGLONG ticks = 0;
  QueryUnbiasedInterruptTime(&ticks);
  return std::chrono::nanoseconds(static_cast<std::int64_t>(ticks) * kNanosecondsPerTick);
}
#else
std::chrono::nanoseconds read(clockid_t clock) {
  timespec time{};
  clock_gettime(clock, &time);
  return std::chrono::seconds(time.tv_sec) + std::chrono::nanoseconds(time.tv_nsec);
}

std::chrono::nanoseconds sinceStart() {
#if defined(__APPLE__)
  return read(CLOCK_MONOTONIC_RAW);
#else
  return read(CLOCK_BOOTTIME);
#endif
}

std::chrono::nanoseconds awakeSinceStart() {
#if defined(__APPLE__)
  return read(CLOCK_UPTIME_RAW);
#else
  return read(CLOCK_MONOTONIC);
#endif
}
#endif

} // namespace

std::chrono::nanoseconds SuspendWatch::timeAsleep() {
  return sinceStart() - awakeSinceStart();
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
