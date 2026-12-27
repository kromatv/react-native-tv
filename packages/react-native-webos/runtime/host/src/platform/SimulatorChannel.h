#pragma once

#include "../threading/ThreadWaker.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <thread>

namespace rnwebos {

/// Cuts what arrives in pieces into lines. A line past 4096 bytes is dropped.
class LineSplitter final {
 public:
  /// Calls `onLine` with every line `bytes` ends, without its newline.
  void add(std::string_view bytes, const std::function<void(std::string line)> &onLine);

 private:
  std::string pending_;
};

/// Where `rn-webos simulator` writes to a running app: a FIFO, or a named pipe
/// on Windows. It is there to be written to until the process ends, which is
/// how `rn-webos simulator` tells a running app from one that is gone.
class SimulatorChannel final {
 public:
  using OnLine = std::function<void(std::string line)>;

  /// Makes the channel and calls `onLine` for each line, on a thread of its
  /// own; null when it cannot be made.
  static std::unique_ptr<SimulatorChannel> open(const std::string &path, OnLine onLine);
  ~SimulatorChannel();

  SimulatorChannel(const SimulatorChannel &) = delete;
  SimulatorChannel &operator=(const SimulatorChannel &) = delete;

 private:
  SimulatorChannel(std::intptr_t descriptor, OnLine onLine);
  void run();

  const std::intptr_t descriptor_;
  const OnLine onLine_;
  const ThreadWaker waker_;
  std::jthread thread_;
};

} // namespace rnwebos
