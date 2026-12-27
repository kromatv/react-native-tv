#pragma once

#include <chrono>
#include <cstdint>
#include <optional>

namespace rntizen::simulator {

/// A thread of this process that another one watches: the processor time it
/// took, and a way to make it wait. Linux, macOS and Windows.
class ThreadHold final {
 public:
  static ThreadHold ofThisThread();
  /// Nothing while no thread has that name.
  static std::optional<ThreadHold> ofThreadNamed(const char *name);

  /// Nothing once the thread has ended.
  std::optional<std::chrono::nanoseconds> processorTime() const;
  /// Makes the thread do nothing for `time`, wherever it is. Returns before
  /// the wait ends, or after it.
  void hold(std::chrono::nanoseconds time) const;

 private:
  explicit ThreadHold(std::uint32_t thread) : thread_(thread) {}

  std::uint32_t thread_;
};

} // namespace rntizen::simulator
