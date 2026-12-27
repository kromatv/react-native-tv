#include "MpvLibrary.h"

#include <dlfcn.h>

#include <array>
#include <bit>

namespace rnwebos::expo::mpv {

namespace {

#if defined(__APPLE__)
constexpr std::array kLibraries{"@rpath/libmpv.2.dylib", "/opt/homebrew/lib/libmpv.2.dylib", "/usr/local/lib/libmpv.2.dylib"};
#elif defined(_WIN32)
constexpr std::array kLibraries{"libmpv-2.dll"};
#else
constexpr std::array kLibraries{"libmpv.so.2"};
#endif

void *openLibrary() {
  for (const char *name : kLibraries) {
    if (void *library = dlopen(name, RTLD_NOW | RTLD_LOCAL)) return library;
  }
  return nullptr;
}

template <typename Function>
bool bind(void *library, const char *name, Function &function) {
  function = std::bit_cast<Function>(dlsym(library, name));
  return function != nullptr;
}

const Api *loadApi() {
  void *library = openLibrary();
  if (library == nullptr) return nullptr;
  static Api api;
  const bool complete =
      bind(library, "mpv_create", api.create) && bind(library, "mpv_initialize", api.initialize) &&
      bind(library, "mpv_terminate_destroy", api.terminateDestroy) &&
      bind(library, "mpv_set_option_string", api.setOptionString) &&
      bind(library, "mpv_command_async", api.commandAsync) &&
      bind(library, "mpv_set_property_async", api.setPropertyAsync) &&
      bind(library, "mpv_get_property_string", api.getPropertyString) &&
      bind(library, "mpv_observe_property", api.observeProperty) &&
      bind(library, "mpv_request_log_messages", api.requestLogMessages) &&
      bind(library, "mpv_wait_event", api.waitEvent) &&
      bind(library, "mpv_set_wakeup_callback", api.setWakeupCallback) &&
      bind(library, "mpv_error_string", api.errorString) && bind(library, "mpv_free", api.free) &&
      bind(library, "mpv_render_context_create", api.renderCreate) &&
      bind(library, "mpv_render_context_set_update_callback", api.renderSetUpdateCallback) &&
      bind(library, "mpv_render_context_update", api.renderUpdate) &&
      bind(library, "mpv_render_context_render", api.render) &&
      bind(library, "mpv_render_context_free", api.renderFree);
  return complete ? &api : nullptr;
}

} // namespace

const Api *api() {
  static const Api *const loaded = loadApi();
  return loaded;
}

} // namespace rnwebos::expo::mpv
