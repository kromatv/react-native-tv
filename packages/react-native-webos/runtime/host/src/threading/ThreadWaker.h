#pragma once

namespace rnwebos {

/// Wakes a thread that waits in `poll`: the thread polls `descriptor()` for
/// POLLIN beside its own, and calls `reset` once it woke.
class ThreadWaker final {
 public:
  ThreadWaker();
  ~ThreadWaker();

  ThreadWaker(const ThreadWaker &) = delete;
  ThreadWaker &operator=(const ThreadWaker &) = delete;

  int descriptor() const;
  /// From any thread. Before the thread polls, its next poll returns at once.
  void wake() const;
  /// Forgets every wake so far.
  void reset() const;

 private:
  int reader_{-1};
  int writer_{-1};
};

} // namespace rnwebos
