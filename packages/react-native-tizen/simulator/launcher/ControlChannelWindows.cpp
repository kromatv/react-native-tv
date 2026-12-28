#if defined(_WIN32)

#include "ControlChannel.h"

#include <Ecore.h>

#include <windows.h>

#include <array>
#include <thread>
#include <utility>

namespace rntizen::simulator {

namespace {

constexpr DWORD kBufferSize = 4096;

using OnLine = ControlChannel::OnLine;

struct Lines {
  std::shared_ptr<const OnLine> onLine;
  std::string bytes;
  std::shared_ptr<LineSplitter> splitter;
};

void deliver(void *data) {
  const std::unique_ptr<Lines> lines(static_cast<Lines *>(data));
  for (const auto &line : lines->splitter->add(lines->bytes)) {
    if (*lines->onLine) (*lines->onLine)(line);
  }
}

/// Reads one writer after the other for as long as the process runs.
[[noreturn]] void readWriters(HANDLE pipe, const std::shared_ptr<const OnLine> &onLine) {
  std::array<char, kBufferSize> buffer{};
  while (true) {
    const auto splitter = std::make_shared<LineSplitter>();
    ConnectNamedPipe(pipe, nullptr);
    DWORD count = 0;
    while (ReadFile(pipe, buffer.data(), buffer.size(), &count, nullptr) != 0) {
      ecore_main_loop_thread_safe_call_async(
          deliver, new Lines{.onLine = onLine, .bytes = {buffer.data(), count}, .splitter = splitter});
    }
    DisconnectNamedPipe(pipe);
  }
}

class NamedPipe final : public ControlChannel {
 public:
  NamedPipe(HANDLE pipe, OnLine onLine) : onLine_(std::make_shared<OnLine>(std::move(onLine))) {
    std::thread(readWriters, pipe, onLine_).detach();
  }

  ~NamedPipe() override {
    *onLine_ = nullptr;
  }

  NamedPipe(const NamedPipe &) = delete;
  NamedPipe &operator=(const NamedPipe &) = delete;

 private:
  const std::shared_ptr<OnLine> onLine_;
};

} // namespace

std::unique_ptr<ControlChannel> ControlChannel::open(const std::string &path, OnLine onLine) {
  const HANDLE pipe = CreateNamedPipeA(
      path.c_str(), PIPE_ACCESS_INBOUND, PIPE_TYPE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 0, kBufferSize, 0,
      nullptr);
  if (pipe == INVALID_HANDLE_VALUE) return nullptr;
  return std::make_unique<NamedPipe>(pipe, std::move(onLine));
}

} // namespace rntizen::simulator

#endif
