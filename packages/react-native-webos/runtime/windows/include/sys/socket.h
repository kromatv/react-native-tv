#pragma once

/** Berkeley sockets over Winsock, whose descriptors an app's native code keeps as ints and closes with close. */
#include <winsock2.h>

#include <ws2tcpip.h>

#define SOCK_CLOEXEC 0

#ifdef __cplusplus
inline int setsockopt(int socket, int level, int name, const void *value, socklen_t size) {
  return ::setsockopt(static_cast<SOCKET>(socket), level, name, static_cast<const char *>(value), size);
}

inline int getsockopt(int socket, int level, int name, void *value, socklen_t *size) {
  return ::getsockopt(static_cast<SOCKET>(socket), level, name, static_cast<char *>(value), size);
}

inline ssize_t send(int socket, const void *data, size_t size, int flags) {
  return ::send(static_cast<SOCKET>(socket), static_cast<const char *>(data), static_cast<int>(size), flags);
}

inline ssize_t sendto(int socket, const void *data, size_t size, int flags, const sockaddr *to, socklen_t length) {
  return ::sendto(static_cast<SOCKET>(socket), static_cast<const char *>(data), static_cast<int>(size), flags, to,
                  length);
}

inline ssize_t recv(int socket, void *data, size_t size, int flags) {
  return ::recv(static_cast<SOCKET>(socket), static_cast<char *>(data), static_cast<int>(size), flags);
}

inline ssize_t recvfrom(int socket, void *data, size_t size, int flags, sockaddr *from, socklen_t *length) {
  return ::recvfrom(static_cast<SOCKET>(socket), static_cast<char *>(data), static_cast<int>(size), flags, from,
                    length);
}
#endif
