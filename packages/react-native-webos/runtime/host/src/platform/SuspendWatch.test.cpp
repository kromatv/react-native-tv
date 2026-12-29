#include "SuspendWatch.h"

#include "../threading/MainLoop.test.h"

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>

namespace rnwebos {

namespace {

using namespace std::chrono_literals;

std::chrono::nanoseconds asleep{0};

std::chrono::nanoseconds fakeClock() {
  return asleep;
}

} // namespace

TEST_CASE("SuspendWatch tells once when the computer comes back from sleep") {
  const testing::MainLoopScope mainLoop;
  asleep = 1min;
  std::atomic<bool> woke{false};
  int times = 0;
  const SuspendWatch watch(
      [&] {
        ++times;
        woke = true;
      },
      fakeClock);

  asleep += 8h;
  REQUIRE(mainLoop.runUntil(woke));
  mainLoop.runFor(1200ms);

  CHECK(times == 1);
}

TEST_CASE("SuspendWatch takes the time between two clock reads for no sleep") {
  const testing::MainLoopScope mainLoop;
  asleep = 0ns;
  int times = 0;
  const SuspendWatch watch([&] { ++times; }, fakeClock);

  asleep += 2ms;
  mainLoop.runFor(1200ms);

  CHECK(times == 0);
}

TEST_CASE("SuspendWatch reads how long the computer has slept from its clocks") {
  CHECK(SuspendWatch::timeAsleep() > -1ms);
}

} // namespace rnwebos
