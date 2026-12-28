#if defined(__linux__)

#include "ThreadHold.h"

#include <signal.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#include <bit>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <system_error>

namespace rntizen::simulator {

namespace {

using std::chrono::nanoseconds;

constexpr long kNanosecondsPerSecond = 1'000'000'000;

void waitOut(int, siginfo_t *info, void *) {
  const int before = errno;
  const auto owed = static_cast<long>(std::bit_cast<std::intptr_t>(info->si_value.sival_ptr));
  timespec left{.tv_sec = owed / kNanosecondsPerSecond, .tv_nsec = owed % kNanosecondsPerSecond};
  while (nanosleep(&left, &left) != 0) continue;
  errno = before;
}

void installHandler() {
  static std::once_flag once;
  std::call_once(once, [] {
    struct sigaction action{};
    action.sa_sigaction = waitOut;
    action.sa_flags = SA_RESTART | SA_SIGINFO;
    sigemptyset(&action.sa_mask);
    sigaction(SIGRTMIN, &action, nullptr);
  });
}

/// Linux's encoding of the processor time clock of any thread of the process:
/// pthread_getcpuclockid gives it for a pthread_t, which only its owner has.
clockid_t processorClockOf(std::uint32_t thread) {
  return static_cast<clockid_t>(~thread << 3 | 6);
}

} // namespace

ThreadHold ThreadHold::ofThisThread() {
  return ThreadHold(static_cast<std::uint32_t>(syscall(SYS_gettid)));
}

std::optional<ThreadHold> ThreadHold::ofThreadNamed(const char *name) {
  std::error_code ended;
  for (const auto &task : std::filesystem::directory_iterator("/proc/self/task", ended)) {
    std::string found;
    std::getline(std::ifstream(task.path() / "comm"), found);
    if (found == name) return ThreadHold(static_cast<std::uint32_t>(std::stoul(task.path().filename())));
  }
  return std::nullopt;
}

std::optional<nanoseconds> ThreadHold::processorTime() const {
  timespec time{};
  if (clock_gettime(processorClockOf(thread_), &time) != 0) return std::nullopt;
  return std::chrono::seconds(time.tv_sec) + nanoseconds(time.tv_nsec);
}

void ThreadHold::hold(nanoseconds time) const {
  installHandler();
  siginfo_t info{};
  info.si_signo = SIGRTMIN;
  info.si_code = SI_QUEUE;
  info.si_pid = getpid();
  info.si_uid = getuid();
  info.si_value.sival_ptr = std::bit_cast<void *>(static_cast<std::intptr_t>(time.count()));
  syscall(SYS_rt_tgsigqueueinfo, getpid(), thread_, SIGRTMIN, &info);
}

} // namespace rntizen::simulator

#endif
