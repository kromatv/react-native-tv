#include <dlfcn.h>

#include <windows.h>

static _Thread_local DWORD failure = 0;

static void *kept(void *result) {
  failure = result == NULL ? GetLastError() : 0;
  return result;
}

void *dlopen(const char *name, int flags) {
  (void)flags;
  return kept(name == NULL ? GetModuleHandleW(NULL) : LoadLibraryA(name));
}

void *dlsym(void *library, const char *name) {
  const HMODULE module = library == RTLD_DEFAULT ? GetModuleHandleW(NULL) : library;
  return kept((void *)GetProcAddress(module, name));
}

int dlclose(void *library) {
  return library == GetModuleHandleW(NULL) || FreeLibrary(library) ? 0 : -1;
}

char *dlerror(void) {
  static _Thread_local char message[256];
  if (failure == 0) return NULL;
  const DWORD length = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL,
                                      failure, 0, message, sizeof message, NULL);
  if (length == 0) wsprintfA(message, "Windows error %lu", failure);
  failure = 0;
  return message;
}

int dladdr(const void *address, Dl_info *info) {
  static _Thread_local char file[MAX_PATH];
  HMODULE module = NULL;
  if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                          (LPCSTR)address, &module)) {
    return 0;
  }
  GetModuleFileNameA(module, file, sizeof file);
  for (char *character = file; *character != '\0'; ++character) {
    if (*character == '\\') *character = '/';
  }
  *info = (Dl_info){.dli_fname = file, .dli_fbase = module, .dli_sname = NULL, .dli_saddr = NULL};
  return 1;
}
