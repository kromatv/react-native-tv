#pragma once

#include <winsock2.h>

namespace rnwebos {

/// Starts Windows' sockets, which every use of them needs first, once.
inline void startWinsock() {
  static const int started = [] {
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data);
  }();
  static_cast<void>(started);
}

} // namespace rnwebos
