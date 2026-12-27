// What React Native calls of folly's POSIX functions for Windows, without the
// sockets folly's own files bring.

#include <folly/portability/Fcntl.h>
#include <folly/portability/Unistd.h>

#include <io.h>
#include <share.h>
#include <windows.h>

namespace folly::portability {

namespace fcntl {

int open(const char *path, int flags, int mode) {
  int file = -1;
  return _sopen_s(&file, path, flags | _O_BINARY, _SH_DENYNO, mode) == 0 ? file : -1;
}

} // namespace fcntl

namespace unistd {

int close(int file) {
  return _close(file);
}

long sysconf(int name) {
  SYSTEM_INFO system;
  GetSystemInfo(&system);
  if (name == _SC_PAGESIZE) return static_cast<long>(system.dwAllocationGranularity);
  return name == _SC_NPROCESSORS_ONLN ? static_cast<long>(system.dwNumberOfProcessors) : -1;
}

} // namespace unistd

} // namespace folly::portability
