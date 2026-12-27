#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <posix.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/statvfs.h>
#include <sys/utsname.h>
#include <windows.h>

// A file is read and written as it is, like on a television: Windows would
// change the line ends of one opened without a mode.
__attribute__((constructor)) static void openFilesAsTheyAre(void) {
  _set_fmode(_O_BINARY);
}

static struct timeval duration(FILETIME time) {
  const unsigned long long ticks = ((unsigned long long)time.dwHighDateTime << 32) | time.dwLowDateTime;
  return (struct timeval){.tv_sec = (long)(ticks / 10000000), .tv_usec = (long)(ticks % 10000000 / 10)};
}

int getrusage(int who, struct rusage *usage) {
  FILETIME created;
  FILETIME ended;
  FILETIME kernel;
  FILETIME user;
  if (who != RUSAGE_SELF || !GetProcessTimes(GetCurrentProcess(), &created, &ended, &kernel, &user)) return -1;
  *usage = (struct rusage){.ru_utime = duration(user), .ru_stime = duration(kernel)};
  return 0;
}

int statvfs(const char *path, struct statvfs *stats) {
  ULARGE_INTEGER available;
  ULARGE_INTEGER total;
  if (!GetDiskFreeSpaceExA(path, &available, &total, NULL)) {
    errno = ENOENT;
    return -1;
  }
  *stats = (struct statvfs){.f_frsize = 1, .f_blocks = total.QuadPart, .f_bavail = available.QuadPart};
  return 0;
}

int uname(struct utsname *name) {
#if defined(__aarch64__)
  strcpy(name->machine, "aarch64");
#else
  strcpy(name->machine, "x86_64");
#endif
  return 0;
}

ssize_t pread(int file, void *buffer, size_t size, long long offset) {
  const ULARGE_INTEGER start = {.QuadPart = (unsigned long long)offset};
  OVERLAPPED position = {.Offset = start.LowPart, .OffsetHigh = start.HighPart};
  DWORD count = 0;
  if (ReadFile((HANDLE)_get_osfhandle(file), buffer, (DWORD)size, &count, &position)) return count;
  if (GetLastError() == ERROR_HANDLE_EOF) return 0;
  errno = EIO;
  return -1;
}
