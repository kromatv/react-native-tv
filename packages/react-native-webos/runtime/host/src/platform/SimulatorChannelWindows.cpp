#include "SimulatorChannel.h"

#include <windows.h>

#include <array>
#include <bit>
#include <optional>
#include <stop_token>
#include <utility>

namespace rnwebos {

namespace {

constexpr DWORD kBufferSize = 4096;

/// Waits for what `overlapped` started, or for `stop`: the bytes it moved, or nothing once it failed or was told to stop.
std::optional<DWORD> finished(HANDLE pipe, OVERLAPPED &overlapped, HANDLE stop) {
  const std::array<HANDLE, 2> events{overlapped.hEvent, stop};
  if (WaitForMultipleObjects(events.size(), events.data(), FALSE, INFINITE) != WAIT_OBJECT_0) CancelIoEx(pipe, &overlapped);
  DWORD count = 0;
  if (GetOverlappedResult(pipe, &overlapped, &count, TRUE) == 0) return std::nullopt;
  return count;
}

} // namespace

std::unique_ptr<SimulatorChannel> SimulatorChannel::open(const std::string &path, OnLine onLine) {
  const HANDLE pipe = CreateNamedPipeA(
      path.c_str(), PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED,
      PIPE_TYPE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 0, kBufferSize, 0, nullptr);
  if (pipe == INVALID_HANDLE_VALUE) return nullptr;
  return std::unique_ptr<SimulatorChannel>(new SimulatorChannel(std::bit_cast<std::intptr_t>(pipe), std::move(onLine)));
}

SimulatorChannel::SimulatorChannel(std::intptr_t descriptor, OnLine onLine)
    : descriptor_(descriptor), onLine_(std::move(onLine)), thread_([this] { run(); }) {}

SimulatorChannel::~SimulatorChannel() {
  thread_.request_stop();
  thread_.join();
}

void SimulatorChannel::run() const {
  const auto pipe = std::bit_cast<HANDLE>(descriptor_);
  const HANDLE stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  const std::stop_callback onStop(thread_.get_stop_token(), [stop] { SetEvent(stop); });
  OVERLAPPED overlapped{.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr)};
  std::array<char, kBufferSize> buffer{};
  while (WaitForSingleObject(stop, 0) != WAIT_OBJECT_0) {
    LineSplitter lines;
    if (ConnectNamedPipe(pipe, &overlapped) == 0 && GetLastError() == ERROR_IO_PENDING) finished(pipe, overlapped, stop);
    while (ReadFile(pipe, buffer.data(), buffer.size(), nullptr, &overlapped) != 0 || GetLastError() == ERROR_IO_PENDING) {
      const auto count = finished(pipe, overlapped, stop);
      if (!count.has_value()) break;
      for (auto &line : lines.add({buffer.data(), *count})) onLine_(std::move(line));
    }
    DisconnectNamedPipe(pipe);
  }
  CloseHandle(overlapped.hEvent);
  CloseHandle(stop);
}

} // namespace rnwebos
