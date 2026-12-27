#include <winsock2.h>

#include <poll.h>

#undef pollfd

enum { kMost = 8 };

int posix_poll(struct posix_pollfd *descriptors, size_t count, int timeout) {
  WSAPOLLFD polled[kMost];
  if (count > kMost) return -1;
  for (size_t index = 0; index < count; ++index) {
    polled[index] = (WSAPOLLFD){.fd = (SOCKET)descriptors[index].fd, .events = descriptors[index].events};
  }
  const int ready = WSAPoll(polled, (ULONG)count, timeout);
  for (size_t index = 0; index < count; ++index) descriptors[index].revents = ready > 0 ? polled[index].revents : 0;
  return ready;
}
