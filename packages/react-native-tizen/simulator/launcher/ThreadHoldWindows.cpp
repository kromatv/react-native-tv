#if defined(_WIN32)

#include "ThreadHold.h"

#include <windows.h>

#include <tlhelp32.h>

#include <memory>
#include <string>
#include <string_view>
#include <thread>

namespace rntizen::simulator {

namespace {

using std::chrono::nanoseconds;

constexpr long long kNanosecondsPerTick = 100;

struct CloseHandleOf {
  void operator()(HANDLE handle) const {
    CloseHandle(handle);
  }
};
using OwnedHandle = std::unique_ptr<void, CloseHandleOf>;

OwnedHandle open(std::uint32_t thread, DWORD access) {
  return OwnedHandle(OpenThread(access, FALSE, thread));
}

bool isNamed(std::uint32_t thread, std::wstring_view name) {
  const auto handle = open(thread, THREAD_QUERY_LIMITED_INFORMATION);
  PWSTR found = nullptr;
  if (handle == nullptr || FAILED(GetThreadDescription(handle.get(), &found))) return false;
  const bool named = found == name;
  LocalFree(found);
  return named;
}

nanoseconds durationOf(FILETIME time) {
  const auto ticks = static_cast<long long>(time.dwHighDateTime) << 32 | time.dwLowDateTime;
  return nanoseconds(ticks * kNanosecondsPerTick);
}

} // namespace

ThreadHold ThreadHold::ofThisThread() {
  return ThreadHold(GetCurrentThreadId());
}

std::optional<ThreadHold> ThreadHold::ofThreadNamed(const char *name) {
  const std::string_view narrow(name);
  const std::wstring wide(narrow.begin(), narrow.end());
  const HANDLE taken = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
  if (taken == INVALID_HANDLE_VALUE) return std::nullopt;
  const OwnedHandle snapshot(taken);
  THREADENTRY32 entry{};
  entry.dwSize = sizeof entry;
  for (BOOL more = Thread32First(snapshot.get(), &entry); more != 0; more = Thread32Next(snapshot.get(), &entry)) {
    if (entry.th32OwnerProcessID == GetCurrentProcessId() && isNamed(entry.th32ThreadID, wide)) {
      return ThreadHold(entry.th32ThreadID);
    }
  }
  return std::nullopt;
}

std::optional<nanoseconds> ThreadHold::processorTime() const {
  const auto handle = open(thread_, THREAD_QUERY_LIMITED_INFORMATION);
  FILETIME created;
  FILETIME ended;
  FILETIME kernel;
  FILETIME user;
  if (handle == nullptr || GetThreadTimes(handle.get(), &created, &ended, &kernel, &user) == 0) return std::nullopt;
  return durationOf(kernel) + durationOf(user);
}

void ThreadHold::hold(nanoseconds time) const {
  const auto handle = open(thread_, THREAD_SUSPEND_RESUME);
  if (handle == nullptr || SuspendThread(handle.get()) == static_cast<DWORD>(-1)) return;
  std::this_thread::sleep_for(time);
  ResumeThread(handle.get());
}

} // namespace rntizen::simulator

#endif
