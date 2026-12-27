#pragma once

#include <winsock2.h>

/** poll for sockets, whose descriptors the runtime keeps as ints; Windows' own struct holds a pointer-sized one. */
struct posix_pollfd {
  int fd;
  short events;
  short revents;
};

#ifdef __cplusplus
extern "C" {
#endif

int posix_poll(struct posix_pollfd *descriptors, size_t count, int timeout);

#ifdef __cplusplus
}
#endif

#define pollfd posix_pollfd
#define poll posix_poll
