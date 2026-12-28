#include "TvSpeed.h"

#include "Log.h"
#include "ThreadHold.h"

#include <pthread.h>
#include <time.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <format>
#include <optional>
#include <utility>

namespace rntizen::simulator {

namespace {

using namespace std::chrono_literals;
using std::chrono::nanoseconds;

constexpr const char *kJavaScriptThread = "rn-js";
constexpr nanoseconds kWatchEvery = 200us;
constexpr nanoseconds kWatchIdleEvery = 1ms;
constexpr nanoseconds kSearchEvery = 20ms;
constexpr nanoseconds kShortestWait = 100us;
/// What `probe` takes on the computer the slowness of the TVs was read on.
constexpr nanoseconds kReferenceProbe = 509us;

void nameThisThread(const char *name) {
#if defined(__APPLE__)
  pthread_setname_np(name);
#else
  pthread_setname_np(pthread_self(), name);
#endif
}

/// Makes one thread wait for the time a TV would still work, until it ends.
class SlowThread final {
 public:
  SlowThread(ThreadHold thread, double slowness)
      : thread_(thread), slowness_(slowness), seen_(thread.processorTime().value_or(0ns)) {}

  /// How long to leave the thread alone; nothing once it has ended.
  std::optional<nanoseconds> charge() {
    const auto taken = thread_.processorTime();
    if (!taken) return std::nullopt;
    const auto worked = *taken - seen_;
    if (worked <= 0ns) return kWatchIdleEvery;
    seen_ = *taken;
    owed_ += std::chrono::duration_cast<nanoseconds>(worked * (slowness_ - 1));
    if (owed_ < kShortestWait) return kWatchEvery;
    const auto wait = std::exchange(owed_, 0ns);
    const auto until = std::chrono::steady_clock::now() + wait;
    thread_.hold(wait);
    return std::max<nanoseconds>(until - std::chrono::steady_clock::now(), 0ns) + kWatchEvery;
  }

 private:
  const ThreadHold thread_;
  const double slowness_;
  nanoseconds seen_;
  nanoseconds owed_{0};
};

void slowDown(const std::stop_token &stopped, SlowThread thread) {
  while (!stopped.stop_requested()) {
    const auto rest = thread.charge();
    if (!rest) return;
    std::this_thread::sleep_for(*rest);
  }
}

void slowMainLoop(const std::stop_token &stopped, ThreadHold thread, double slowness) {
  nameThisThread("tv-speed");
  slowDown(stopped, SlowThread(thread, slowness));
}

void slowJavaScript(const std::stop_token &stopped, double slowness) {
  nameThisThread("tv-speed-js");
  while (!stopped.stop_requested()) {
    if (const auto thread = ThreadHold::ofThreadNamed(kJavaScriptThread)) slowDown(stopped, SlowThread(*thread, slowness));
    std::this_thread::sleep_for(kSearchEvery);
  }
}

nanoseconds processorTime() {
  timespec time{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time);
  return std::chrono::seconds(time.tv_sec) + nanoseconds(time.tv_nsec);
}

/// What an interpreter does most: a load, a branch on it and a little arithmetic.
nanoseconds probe() {
  constexpr std::uint32_t kCells = 4096;
  constexpr int kSteps = 200'000;
  std::array<std::uint32_t, kCells> cells{};
  for (std::uint32_t cell = 0; cell < kCells; ++cell) cells[cell] = cell * 2654435761U;
  auto fastest = nanoseconds::max();
  volatile std::uint32_t result = 0;
  for (std::uint32_t round = 0; round < 12; ++round) {
    const auto start = processorTime();
    std::uint32_t value = round;
    for (int step = 0; step < kSteps; ++step) {
      const auto cell = cells[value % kCells];
      value = (cell & 64) != 0 ? value * 31 + cell : value ^ (cell >> 3);
    }
    result = value;
    fastest = std::min(fastest, processorTime() - start);
  }
  static_cast<void>(result);
  return fastest;
}

} // namespace

std::vector<std::jthread> runAtTvSpeed(const char *slowness) {
  double mainLoop = 0;
  double javascript = 0;
  if (slowness == nullptr || std::sscanf(slowness, "%lf %lf", &mainLoop, &javascript) != 2) return {};
  const double speed = static_cast<double>(kReferenceProbe.count()) / static_cast<double>(probe().count());
  mainLoop = std::max(1.0, mainLoop * speed);
  javascript = std::max(1.0, javascript * speed);
  logInfo(std::format("At a TV's speed: the main loop {:.1f} times slower, JavaScript {:.1f} times", mainLoop, javascript));
  std::vector<std::jthread> watchers;
  watchers.emplace_back(slowMainLoop, ThreadHold::ofThisThread(), mainLoop);
  watchers.emplace_back(slowJavaScript, javascript);
  return watchers;
}

} // namespace rntizen::simulator
