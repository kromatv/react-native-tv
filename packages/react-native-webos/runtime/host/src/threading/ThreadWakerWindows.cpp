#include "ThreadWaker.h"

#include "platform/Winsock.h"

#include <ws2tcpip.h>

#include <array>

namespace rnwebos {

// WSAPoll waits for sockets only: one that sends to itself stands in for a pipe.
ThreadWaker::ThreadWaker() {
  startWinsock();
  const auto self = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (self == INVALID_SOCKET) return;
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  int length = sizeof address;
  auto *name = reinterpret_cast<sockaddr *>(&address);
  u_long nonBlocking = 1;
  if (bind(self, name, length) != 0 || getsockname(self, name, &length) != 0 || connect(self, name, length) != 0 ||
      ioctlsocket(self, FIONBIO, &nonBlocking) != 0) {
    closesocket(self);
    return;
  }
  reader_ = static_cast<int>(self);
  writer_ = reader_;
}

ThreadWaker::~ThreadWaker() {
  if (reader_ >= 0) closesocket(static_cast<SOCKET>(reader_));
}

int ThreadWaker::descriptor() const {
  return reader_;
}

void ThreadWaker::wake() const {
  constexpr char kByte = 1;
  send(static_cast<SOCKET>(writer_), &kByte, sizeof kByte, 0);
}

void ThreadWaker::reset() const {
  std::array<char, 64> bytes{};
  while (recv(static_cast<SOCKET>(reader_), bytes.data(), bytes.size(), 0) > 0) continue;
}

} // namespace rnwebos
