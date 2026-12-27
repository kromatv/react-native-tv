#include "ThreadWaker.h"

#include <doctest/doctest.h>
#include <poll.h>

#include <thread>

namespace rntizen {

namespace {

bool isWoken(const ThreadWaker &waker, int timeoutMs = 0) {
  pollfd target{.fd = waker.descriptor(), .events = POLLIN, .revents = 0};
  return poll(&target, 1, timeoutMs) == 1;
}

} // namespace

TEST_CASE("ThreadWaker wakes a thread that waits in poll, until it is reset") {
  const ThreadWaker waker;
  CHECK_FALSE(isWoken(waker));

  std::thread other([&waker] { waker.wake(); });
  CHECK(isWoken(waker, 5000));
  other.join();

  waker.reset();
  CHECK_FALSE(isWoken(waker));
}

TEST_CASE("ThreadWaker forgets any number of wakes at once") {
  const ThreadWaker waker;
  for (int wake = 0; wake < 100'000; ++wake) waker.wake();

  waker.reset();

  CHECK_FALSE(isWoken(waker));
}

} // namespace rntizen
