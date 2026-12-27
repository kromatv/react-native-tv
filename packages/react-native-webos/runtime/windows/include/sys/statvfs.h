#pragma once

struct statvfs {
  unsigned long f_frsize;
  unsigned long long f_blocks;
  unsigned long long f_bavail;
};

#ifdef __cplusplus
extern "C" {
#endif

int statvfs(const char *path, struct statvfs *stats);

#ifdef __cplusplus
}
#endif
