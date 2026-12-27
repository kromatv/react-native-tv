#include "TcpConnection.h"

#include "platform/Winsock.h"

#include <poll.h>
#include <ws2tcpip.h>

#include <algorithm>

namespace rnwebos {

namespace {

constexpr int kPollSliceMs = 250;
constexpr std::size_t kMaxChunk = 1 << 30;

bool setBlocking(SOCKET socket, bool blocking) {
  u_long nonBlocking = blocking ? 0 : 1;
  return ioctlsocket(socket, FIONBIO, &nonBlocking) == 0;
}

bool awaitConnected(SOCKET socket, std::chrono::milliseconds timeout, const std::function<bool()> &cancelled) {
  for (int waited = 0; waited < timeout.count() && !cancelled(); waited += kPollSliceMs) {
    posix_pollfd target{.fd = static_cast<int>(socket), .events = POLLOUT, .revents = 0};
    const int ready = poll(&target, 1, kPollSliceMs);
    if (ready < 0) return false;
    if (ready == 0) continue;
    int error = 0;
    int length = sizeof error;
    return getsockopt(socket, SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&error), &length) == 0 && error == 0;
  }
  return false;
}

} // namespace

int connectTcp(
    const std::string &host,
    std::uint16_t port,
    std::chrono::milliseconds timeout,
    const std::function<bool()> &cancelled) {
  startWinsock();
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  if (inet_pton(AF_INET, host.c_str(), &address.sin_addr) != 1) return -1;
  const auto candidate = socket(AF_INET, SOCK_STREAM, 0);
  if (candidate == INVALID_SOCKET) return -1;
  setBlocking(candidate, false);
  const bool connected = connect(candidate, reinterpret_cast<sockaddr *>(&address), sizeof address) == 0 ||
                         (WSAGetLastError() == WSAEWOULDBLOCK && awaitConnected(candidate, timeout, cancelled));
  if (connected && setBlocking(candidate, true)) return static_cast<int>(candidate);
  closesocket(candidate);
  return -1;
}

bool peerHasClosed(int socket) {
  posix_pollfd target{.fd = socket, .events = POLLIN, .revents = 0};
  if (poll(&target, 1, 0) <= 0) return false;
  if ((target.revents & (POLLERR | POLLHUP)) != 0) return true;
  char byte = 0;
  return recv(static_cast<SOCKET>(socket), &byte, 1, MSG_PEEK) <= 0;
}

bool sendAll(int socket, const void *data, std::size_t size) {
  const auto *bytes = static_cast<const char *>(data);
  std::size_t sent = 0;
  while (sent < size) {
    const auto chunk = static_cast<int>(std::min(size - sent, kMaxChunk));
    const int written = send(static_cast<SOCKET>(socket), bytes + sent, chunk, 0);
    if (written <= 0) return false;
    sent += static_cast<std::size_t>(written);
  }
  return true;
}

std::size_t receiveSome(int socket, char *data, std::size_t size) {
  const int received = recv(static_cast<SOCKET>(socket), data, static_cast<int>(std::min(size, kMaxChunk)), 0);
  return received > 0 ? static_cast<std::size_t>(received) : 0;
}

void shutDownTcp(int socket) {
  shutdown(static_cast<SOCKET>(socket), SD_BOTH);
}

void closeTcp(int socket) {
  closesocket(static_cast<SOCKET>(socket));
}

} // namespace rnwebos
