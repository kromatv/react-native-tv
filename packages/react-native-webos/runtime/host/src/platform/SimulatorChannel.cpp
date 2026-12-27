#include "SimulatorChannel.h"

#include <fcntl.h>
#include <poll.h>
#include <sys/stat.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <utility>

namespace rnwebos {

std::unique_ptr<SimulatorChannel> SimulatorChannel::open(const std::string &path, OnLine onLine) {
  if (mkfifo(path.c_str(), S_IRUSR | S_IWUSR) != 0 && errno != EEXIST) return nullptr;
  // Read and write, so the FIFO never reports end of file between two writers.
  const int fifo = ::open(path.c_str(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
  if (fifo < 0) return nullptr;
  return std::unique_ptr<SimulatorChannel>(new SimulatorChannel(fifo, std::move(onLine)));
}

SimulatorChannel::SimulatorChannel(std::intptr_t descriptor, OnLine onLine)
    : descriptor_(descriptor), onLine_(std::move(onLine)), thread_([this] { run(); }) {}

SimulatorChannel::~SimulatorChannel() {
  thread_.request_stop();
  waker_.wake();
  thread_.join();
}

void SimulatorChannel::run() const {
  LineSplitter lines;
  std::array<char, 1024> buffer{};
  const auto fifo = static_cast<int>(descriptor_);
  std::array<pollfd, 2> fds{
      {{.fd = fifo, .events = POLLIN, .revents = 0}, {.fd = waker_.descriptor(), .events = POLLIN, .revents = 0}}};
  const auto stop = thread_.get_stop_token();
  while (!stop.stop_requested()) {
    if (poll(fds.data(), fds.size(), -1) < 0 || (fds[0].revents & POLLIN) == 0) continue;
    const auto count = read(fifo, buffer.data(), buffer.size());
    if (count <= 0) continue;
    for (auto &line : lines.add({buffer.data(), static_cast<std::size_t>(count)})) onLine_(std::move(line));
  }
}

} // namespace rnwebos
