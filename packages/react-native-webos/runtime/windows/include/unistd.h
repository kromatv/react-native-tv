#pragma once

#include_next <unistd.h>

#include <io.h>

static inline int fsync(int file) {
  return _commit(file);
}
