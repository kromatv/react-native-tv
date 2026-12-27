#include "TvSpeed.h"

#include "../logging/Log.h"

#include <pthread.h>
#include <signal.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <thread>

namespace rnwebos {

namespace {

using namespace std::chrono_literals;
using std::chrono::nanoseconds;

constexpr const char *kJavaScriptThread = "rn-js";
constexpr nanoseconds kWatchEvery = 200us;
constexpr nanoseconds kWatchIdleEvery = 1ms;
constexpr nanoseconds kShortestWait = 100us;
constexpr int kSearchTicks = 20;
/// What `probe` takes on the computer the slowness of the TVs was read on.
constexpr nanoseconds kReferenceProbe = 509us;

std::array<std::atomic<std::int64_t>, 2> waits;

nanoseconds timeOf(clockid_t clock) {
  timespec time{};
  if (clock_gettime(clock, &time) != 0) return nanoseconds::min();
  return std::chrono::seconds(time.tv_sec) + nanoseconds(time.tv_nsec);
}

void waitOut(int /*signal*/, siginfo_t *info, void * /*context*/) {
  const int before = errno;
  const auto owed = waits[static_cast<std::size_t>(info->si_value.sival_int & 1)].exchange(0);
  timespec left{.tv_sec = owed / 1'000'000'000, .tv_nsec = owed % 1'000'000'000};
  while (nanosleep(&left, &left) != 0) continue;
  errno = before;
}

/// Makes one thread of this process wait for the time a TV would still work.
class SlowThread final {
 public:
  SlowThread(int index, double slowness) : index_(index), slowness_(slowness) {}

  bool isFollowing() const {
    return thread_ != 0;
  }

  /// Linux's encoding of the processor time clock of any thread of the process:
  /// pthread_getcpuclockid gives it for a pthread_t, which only its owner has.
  void follow(pid_t thread) {
    thread_ = thread;
    clock_ = static_cast<clockid_t>(~static_cast<unsigned>(thread) << 3 | 6);
    seen_ = timeOf(clock_);
    owed_ = 0ns;
    waits[static_cast<std::size_t>(index_)] = 0;
  }

  /// Whether the thread worked since the last call.
  bool charge() {
    if (!isFollowing()) return false;
    const auto taken = timeOf(clock_);
    if (taken == nanoseconds::min()) {
      thread_ = 0;
      return false;
    }
    const auto worked = taken - seen_;
    if (worked <= 0ns) return false;
    seen_ = taken;
    owed_ += std::chrono::duration_cast<nanoseconds>(worked * (slowness_ - 1));
    if (owed_ >= kShortestWait && waits[static_cast<std::size_t>(index_)] == 0) hold();
    return true;
  }

 private:
  void hold() {
    siginfo_t info{};
    info.si_signo = SIGRTMIN;
    info.si_code = SI_QUEUE;
    info.si_pid = getpid();
    info.si_uid = getuid();
    info.si_value.sival_int = index_;
    waits[static_cast<std::size_t>(index_)] = owed_.count();
    owed_ = 0ns;
    syscall(SYS_rt_tgsigqueueinfo, getpid(), thread_, SIGRTMIN, &info);
  }

  const int index_;
  const double slowness_;
  pid_t thread_{0};
  clockid_t clock_{};
  nanoseconds seen_{0};
  nanoseconds owed_{0};
};

pid_t javaScriptThread() {
  std::error_code ended;
  for (const auto &task : std::filesystem::directory_iterator("/proc/self/task", ended)) {
    std::string name;
    std::getline(std::ifstream(task.path() / "comm"), name);
    if (name == kJavaScriptThread) return std::stoi(task.path().filename());
  }
  return 0;
}

[[noreturn]] void watch(SlowThread mainLoop, SlowThread javascript) {
  pthread_setname_np(pthread_self(), "tv-speed");
  for (int tick = 0;; tick = (tick + 1) % kSearchTicks) {
    const bool mainWorked = mainLoop.charge();
    const bool javascriptWorked = javascript.charge();
    if (!javascript.isFollowing() && tick == 0) {
      if (const auto thread = javaScriptThread(); thread != 0) javascript.follow(thread);
    }
    std::this_thread::sleep_for(mainWorked || javascriptWorked ? kWatchEvery : kWatchIdleEvery);
  }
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
    const auto start = timeOf(CLOCK_THREAD_CPUTIME_ID);
    std::uint32_t value = round;
    for (int step = 0; step < kSteps; ++step) {
      const auto cell = cells[value % kCells];
      value = (cell & 64) != 0 ? value * 31 + cell : value ^ (cell >> 3);
    }
    result = value;
    fastest = std::min(fastest, timeOf(CLOCK_THREAD_CPUTIME_ID) - start);
  }
  static_cast<void>(result);
  return fastest;
}

} // namespace

void runAtTvSpeed(const char *slowness) {
  double mainLoop = 0;
  double javascript = 0;
  if (slowness == nullptr || std::sscanf(slowness, "%lf %lf", &mainLoop, &javascript) != 2) return;
  const double speed = static_cast<double>(kReferenceProbe.count()) / static_cast<double>(probe().count());
  mainLoop = std::max(1.0, mainLoop * speed);
  javascript = std::max(1.0, javascript * speed);
  struct sigaction action {};
  action.sa_sigaction = waitOut;
  action.sa_flags = SA_SIGINFO | SA_RESTART;
  sigemptyset(&action.sa_mask);
  sigaction(SIGRTMIN, &action, nullptr);
  SlowThread main(0, mainLoop);
  main.follow(static_cast<pid_t>(syscall(SYS_gettid)));
  std::thread(watch, main, SlowThread(1, javascript)).detach();
  log(LogLevel::Info,
      std::format("At a TV's speed: the main loop {:.1f} times slower, JavaScript {:.1f} times", mainLoop, javascript));
}

} // namespace rnwebos
