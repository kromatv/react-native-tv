#pragma once

#include "MainLoop.h"

#include <chrono>
#include <functional>

namespace rnwebos {

/// Tells when the computer comes back from sleep, which nothing announces to a
/// program that slept with it. Main thread only.
class SuspendWatch final {
 public:
  using Clock = std::function<std::chrono::nanoseconds()>;

  /// How long the computer has slept since it started.
  static std::chrono::nanoseconds timeAsleep();

  /// Calls `woke` within a second or so of the computer waking.
  explicit SuspendWatch(std::function<void()> woke, Clock asleep = timeAsleep);
  ~SuspendWatch();

  SuspendWatch(const SuspendWatch &) = delete;
  SuspendWatch &operator=(const SuspendWatch &) = delete;

 private:
  void watch();

  const std::function<void()> woke_;
  const Clock asleep_;
  std::chrono::nanoseconds seen_;
  MainLoop::Id timer_{0};
};

} // namespace rnwebos
