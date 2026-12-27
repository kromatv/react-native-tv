#include <sys/mman.h>

#include <errno.h>
#include <io.h>
#include <windows.h>

void *mmap(void *address, size_t length, int protection, int flags, int file, off_t offset) {
  (void)flags;
  if (address != NULL || offset != 0 || protection != PROT_READ) {
    errno = EINVAL;
    return MAP_FAILED;
  }
  const HANDLE mapping =
      CreateFileMappingW((HANDLE)_get_osfhandle(file), NULL, PAGE_READONLY, 0, 0, NULL);
  if (mapping == NULL) {
    errno = EACCES;
    return MAP_FAILED;
  }
  void *view = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, length);
  CloseHandle(mapping);
  if (view != NULL) return view;
  errno = ENOMEM;
  return MAP_FAILED;
}

int munmap(void *address, size_t length) {
  (void)length;
  return UnmapViewOfFile(address) ? 0 : -1;
}
