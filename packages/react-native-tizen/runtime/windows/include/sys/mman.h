#pragma once

#include <sys/types.h>

#define PROT_READ 1
#define PROT_WRITE 2
#define MAP_SHARED 1
#define MAP_PRIVATE 2
#define MAP_FAILED ((void *)-1)

#ifdef __cplusplus
extern "C" {
#endif

/** Maps a file for reading, from its start; anything else fails with EINVAL. */
void *mmap(void *address, size_t length, int protection, int flags, int file, off_t offset);
int munmap(void *address, size_t length);

#ifdef __cplusplus
}
#endif
