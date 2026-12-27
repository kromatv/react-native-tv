#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>

namespace rntizen::simulator {

/// Cuts what arrives in pieces into lines, and drops one too long to be a command.
class LineSplitter final {
 public:
  /// Calls `onLine` with every line `bytes` ends, without its newline.
  void add(std::string_view bytes, const std::function<void(const std::string &line)> &onLine);

 private:
  std::string pending_;
};

/// Where `rn-tizen simulator` writes to a running app: a FIFO, or a named pipe
/// on Windows. It is there to be written to until the process ends:
/// `rn-tizen simulator` takes an app whose channel nobody reads for one that is
/// gone, and starts the next.
class ControlChannel {
 public:
  using OnLine = std::function<void(const std::string &line)>;

  /// Calls `onLine` for each line, on the main thread, until the channel is
  /// destroyed. Null when it cannot be made at `path`.
  static std::unique_ptr<ControlChannel> open(const std::string &path, OnLine onLine);

  virtual ~ControlChannel() = default;
};

} // namespace rntizen::simulator
