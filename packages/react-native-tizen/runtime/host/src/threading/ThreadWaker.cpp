#include "ThreadWaker.h"

#include <fcntl.h>
#include <unistd.h>

#include <array>

namespace rntizen {

ThreadWaker::ThreadWaker() {
  std::array<int, 2> ends{-1, -1};
  if (pipe(ends.data()) != 0) return;
  for (const int end : ends) {
    fcntl(end, F_SETFD, FD_CLOEXEC);
    fcntl(end, F_SETFL, O_NONBLOCK);
  }
  reader_ = ends[0];
  writer_ = ends[1];
}

ThreadWaker::~ThreadWaker() {
  if (reader_ >= 0) close(reader_);
  if (writer_ >= 0) close(writer_);
}

int ThreadWaker::descriptor() const {
  return reader_;
}

// A full pipe refuses the byte, and wakes the thread all the same.
void ThreadWaker::wake() const {
  constexpr char kByte = 1;
  [[maybe_unused]] const auto ignored = write(writer_, &kByte, sizeof kByte);
}

void ThreadWaker::reset() const {
  std::array<char, 64> bytes{};
  while (read(reader_, bytes.data(), bytes.size()) > 0) continue;
}

} // namespace rntizen
