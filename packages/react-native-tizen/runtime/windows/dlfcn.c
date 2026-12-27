#include <dlfcn.h>

#include <windows.h>

#include <psapi.h>

#define MAX_MODULES 512

static _Thread_local DWORD failure = 0;

static void *kept(void *result) {
  failure = result == NULL ? GetLastError() : 0;
  return result;
}

void *dlopen(const char *name, int flags) {
  if (name == NULL) return kept(GetModuleHandleW(NULL));
  return kept((flags & RTLD_NOLOAD) != 0 ? GetModuleHandleA(name) : LoadLibraryA(name));
}

static void *symbolInAnyModule(const char *name) {
  HMODULE modules[MAX_MODULES];
  DWORD size = 0;
  if (!EnumProcessModules(GetCurrentProcess(), modules, sizeof modules, &size)) return NULL;
  const DWORD count = (size < sizeof modules ? size : sizeof modules) / sizeof *modules;
  for (DWORD i = 0; i < count; ++i) {
    void *symbol = (void *)GetProcAddress(modules[i], name);
    if (symbol != NULL) return symbol;
  }
  return NULL;
}

void *dlsym(void *library, const char *name) {
  return kept(library == RTLD_DEFAULT ? symbolInAnyModule(name) : (void *)GetProcAddress(library, name));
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
