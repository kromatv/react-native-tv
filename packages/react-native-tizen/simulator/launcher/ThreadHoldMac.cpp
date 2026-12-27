#if defined(__APPLE__)

#include "ThreadHold.h"

#include <mach/mach.h>
#include <pthread.h>

#include <array>
#include <string_view>
#include <thread>

namespace rntizen::simulator {

namespace {

using std::chrono::nanoseconds;

constexpr std::size_t kMaxName = 64;

bool isNamed(thread_act_t thread, std::string_view name) {
  const pthread_t owner = pthread_from_mach_thread_np(thread);
  std::array<char, kMaxName> found{};
  return owner != nullptr && pthread_getname_np(owner, found.data(), found.size()) == 0 && found.data() == name;
}

nanoseconds durationOf(time_value_t time) {
  return std::chrono::seconds(time.seconds) + std::chrono::microseconds(time.microseconds);
}

} // namespace

ThreadHold ThreadHold::ofThisThread() {
  return ThreadHold(pthread_mach_thread_np(pthread_self()));
}

std::optional<ThreadHold> ThreadHold::ofThreadNamed(const char *name) {
  thread_act_array_t threads = nullptr;
  mach_msg_type_number_t count = 0;
  if (task_threads(mach_task_self(), &threads, &count) != KERN_SUCCESS) return std::nullopt;
  std::optional<ThreadHold> found;
  for (mach_msg_type_number_t index = 0; index < count; ++index) {
    if (!found && isNamed(threads[index], name)) {
      found = ThreadHold(threads[index]);
    } else {
      mach_port_deallocate(mach_task_self(), threads[index]);
    }
  }
  vm_deallocate(mach_task_self(), reinterpret_cast<vm_address_t>(threads), count * sizeof(thread_act_t));
  return found;
}

std::optional<nanoseconds> ThreadHold::processorTime() const {
  thread_basic_info_data_t info{};
  mach_msg_type_number_t count = THREAD_BASIC_INFO_COUNT;
  if (thread_info(thread_, THREAD_BASIC_INFO, reinterpret_cast<thread_info_t>(&info), &count) != KERN_SUCCESS) {
    return std::nullopt;
  }
  return durationOf(info.user_time) + durationOf(info.system_time);
}

void ThreadHold::hold(nanoseconds time) const {
  if (thread_suspend(thread_) != KERN_SUCCESS) return;
  std::this_thread::sleep_for(time);
  thread_resume(thread_);
}

} // namespace rntizen::simulator

#endif
