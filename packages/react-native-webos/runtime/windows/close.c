#include <winsock2.h>

#include <io.h>

int close(int descriptor) {
  int type = 0;
  int size = sizeof type;
  if (getsockopt((SOCKET)descriptor, SOL_SOCKET, SO_TYPE, (char *)&type, &size) == 0) {
    return closesocket((SOCKET)descriptor);
  }
  return _close(descriptor);
}
