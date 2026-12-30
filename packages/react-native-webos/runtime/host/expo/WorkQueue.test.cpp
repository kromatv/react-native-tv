#include "WorkQueue.h"

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <set>
#include <stdexcept>
#include <thread>

namespace rnwebos::expo {

namespace {

struct Latch {
  std::mutex mutex;
  std::condition_variable changed;
  int count{0};

  void arrive() {
    std::lock_guard lock(mutex);
    ++count;
    changed.notify_all();
  }

  bool waitFor(int expected) {
    std::unique_lock lock(mutex);
    return changed.wait_for(lock, std::chrono::seconds(5), [&] { return count >= expected; });
  }
};

} // namespace

TEST_CASE("runInBackground runs tasks off the calling thread, several at once") {
  Latch started;
  Latch release;
  Latch finished;
  std::mutex mutex;
  std::set<std::thread::id> threads;
  for (int index = 0; index < 3; ++index) {
    runInBackground([&] {
      {
        std::lock_guard lock(mutex);
        threads.insert(std::this_thread::get_id());
      }
      started.arrive();
      release.waitFor(1);
      finished.arrive();
    });
  }
  CHECK(started.waitFor(3));
  release.arrive();
  REQUIRE(finished.waitFor(3));
  std::lock_guard lock(mutex);
  CHECK(threads.size() == 3);
  CHECK(threads.count(std::this_thread::get_id()) == 0);
}

TEST_CASE("runInBackground keeps running tasks after one throws") {
  Latch done;
  runInBackground([] { throw std::runtime_error("a background task failed"); });
  for (int index = 0; index < 6; ++index) runInBackground([&done] { done.arrive(); });
  CHECK(done.waitFor(6));
}

TEST_CASE("runDownload waits for eight servers at once, and holds up no other task") {
  Latch waiting;
  Latch release;
  Latch finished;
  for (int index = 0; index < 8; ++index) {
    runDownload([&] {
      waiting.arrive();
      release.waitFor(1);
      finished.arrive();
    });
  }
  CHECK(waiting.waitFor(8));

  runInBackground([&finished] { finished.arrive(); });
  CHECK(finished.waitFor(1));

  release.arrive();
  CHECK(finished.waitFor(9));
}

} // namespace rnwebos::expo
