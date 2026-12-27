#include "TvSpeed.h"

#include "../threading/ThreadName.h"

#include <doctest/doctest.h>

#include <time.h>

#include <chrono>
#include <future>
#include <thread>

namespace rnwebos {

namespace {

using namespace std::chrono_literals;
using std::chrono::steady_clock;

std::chrono::nanoseconds processorTime() {
  timespec time{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time);
  return std::chrono::seconds(time.tv_sec) + std::chrono::nanoseconds(time.tv_nsec);
}

/// How many times longer than the processor time it takes the calling thread works.
double slownessOver(std::chrono::nanoseconds work) {
  const auto began = steady_clock::now();
  const auto worked = processorTime();
  while (processorTime() - worked < work) continue;
  return std::chrono::duration<double>(steady_clock::now() - began) / std::chrono::duration<double>(work);
}

} // namespace

TEST_CASE("the main loop takes as long as a TV's, until the returned thread ends") {
  {
    const auto speed = runAtTvSpeed("20 1");
    CHECK(slownessOver(20ms) > 3);
  }
  CHECK(slownessOver(5ms) < 15);
}

TEST_CASE("the JavaScript thread takes as long as a TV's once it is found") {
  const auto speed = runAtTvSpeed("1 20");
  std::promise<double> slowness;
  std::jthread javascript([&slowness] {
    nameThisThread("rn-js");
    std::this_thread::sleep_for(100ms);
    slowness.set_value(slownessOver(20ms));
  });
  CHECK(slowness.get_future().get() > 3);
}

TEST_CASE("the app runs at the computer's speed where no slowness is given") {
  CHECK(runAtTvSpeed(nullptr).empty());
  CHECK(runAtTvSpeed("slow").empty());
}

} // namespace rnwebos
