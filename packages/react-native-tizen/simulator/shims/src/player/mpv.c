#include "mpv.h"

#include <dlfcn.h>
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static const MpvApi *loaded;

static int bind(void *library, const char *name, void *function) {
  void *symbol = dlsym(library, name);
  memcpy(function, &symbol, sizeof symbol);
  return symbol != NULL;
}

static int isWithoutPlayer(void) {
  const char *player = getenv("RN_TIZEN_SIMULATOR_PLAYER");
  return player != NULL && strcmp(player, "none") == 0;
}

static void load(void) {
  static MpvApi api;
  if (isWithoutPlayer()) return;
  void *library = dlopen("libmpv.so.2", RTLD_NOW | RTLD_LOCAL);
  if (library == NULL) return;
  int complete = bind(library, "mpv_create", &api.create) && bind(library, "mpv_initialize", &api.initialize) &&
                 bind(library, "mpv_terminate_destroy", &api.terminateDestroy) &&
                 bind(library, "mpv_set_option_string", &api.setOptionString) &&
                 bind(library, "mpv_set_property_string", &api.setPropertyString) &&
                 bind(library, "mpv_set_property", &api.setProperty) &&
                 bind(library, "mpv_get_property", &api.getProperty) &&
                 bind(library, "mpv_get_property_string", &api.getPropertyString) &&
                 bind(library, "mpv_observe_property", &api.observeProperty) &&
                 bind(library, "mpv_command", &api.command) &&
                 bind(library, "mpv_command_async", &api.commandAsync) &&
                 bind(library, "mpv_wait_event", &api.waitEvent) && bind(library, "mpv_wakeup", &api.wakeup) &&
                 bind(library, "mpv_free", &api.free);
  if (complete) loaded = &api;
}

const MpvApi *mpvApi(void) {
  static pthread_once_t once = PTHREAD_ONCE_INIT;
  pthread_once(&once, load);
  return loaded;
}
