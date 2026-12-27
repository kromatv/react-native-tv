// What Skia's POSIX sources call beyond the C library of Windows, forced in
// front of each of them (cmake/toolchain/windows.cmake).

#pragma once

#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifdef __cplusplus
extern "C" {
#endif
ssize_t pread(int file, void *buffer, size_t size, long long offset);
#ifdef __cplusplus
}

#include <direct.h>
#include <io.h>

#include <clocale>
#include <thread>

constexpr int _SC_NPROCESSORS_ONLN = 0;

inline long sysconf(int) {
  return static_cast<long>(std::thread::hardware_concurrency());
}

inline int mkdir(const char *path, int) {
  return _mkdir(path);
}

// The runtime never leaves the C locale, so there is none to switch back to.
using locale_t = const char *;
constexpr int LC_ALL_MASK = 0;

inline locale_t newlocale(int, const char *name, locale_t) {
  return name;
}

inline locale_t uselocale(locale_t) {
  return "C";
}

inline void freelocale(locale_t) {}
#endif
