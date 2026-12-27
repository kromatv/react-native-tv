#define _GNU_SOURCE

#include "player_state.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *const kOptions[][2] = {
    {"vo", "libmpv"},
    {"hwdec", "no"},
    {"idle", "yes"},
    {"pause", "yes"},
    {"keep-open", "yes"},
    {"keep-open-pause", "no"},
    {"keepaspect", "no"},
    {"sid", "no"},
    {"sub-visibility", "no"},
    {"sub-auto", "no"},
    {"audio-file-auto", "no"},
    {"audio-display", "no"},
    {"audio-fallback-to-null", "yes"},
    {"input-cursor", "no"},
    {"sws-fast", "yes"},
    {"ytdl", "no"},
    {"load-scripts", "no"},
    {"osd-level", "0"},
    {"cache-secs", "30"},
    {"tls-verify", "yes"},
};

player_state_e playerState(player_h player) {
  pthread_mutex_lock(&player->mutex);
  player_state_e state = player->state;
  pthread_mutex_unlock(&player->mutex);
  return state;
}

static void setState(player_h player, player_state_e state) {
  pthread_mutex_lock(&player->mutex);
  player->state = state;
  pthread_mutex_unlock(&player->mutex);
}

static bool isPrepared(player_h player) {
  return playerState(player) >= PLAYER_STATE_READY;
}

double playerNumber(player_h player, const char *name, double missing) {
  double value = 0;
  return player->mpv->getProperty(player->handle, name, MPV_FORMAT_DOUBLE, &value) < 0 ? missing : value;
}

void playerSetNumber(player_h player, const char *name, double value) {
  player->mpv->setProperty(player->handle, name, MPV_FORMAT_DOUBLE, &value);
}

void playerSetFlag(player_h player, const char *name, bool value) {
  int flag = value;
  player->mpv->setProperty(player->handle, name, MPV_FORMAT_FLAG, &flag);
}

/* ALSA complains on stderr at every load where the computer has no sound card. */
static bool hasSound(void) {
#if defined(__APPLE__) || defined(_WIN32)
  return true;
#else
  return access("/dev/snd", F_OK) == 0 || getenv("PULSE_SERVER") != NULL;
#endif
}

static MpvHandle *startMpv(const MpvApi *mpv) {
  MpvHandle *handle = mpv->create();
  if (handle == NULL) return NULL;
  for (size_t i = 0; i < sizeof kOptions / sizeof kOptions[0]; ++i) {
    mpv->setOptionString(handle, kOptions[i][0], kOptions[i][1]);
  }
  if (!hasSound()) mpv->setOptionString(handle, "ao", "null");
  if (mpv->initialize(handle) >= 0) return handle;
  mpv->terminateDestroy(handle);
  return NULL;
}

int player_create(player_h *player) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  *player = NULL;
  const MpvApi *mpv = mpvApi();
  MpvHandle *handle = mpv != NULL ? startMpv(mpv) : NULL;
  if (handle == NULL) return PLAYER_ERROR_FEATURE_NOT_SUPPORTED_ON_DEVICE;
  player_h made = calloc(1, sizeof *made);
  PlayerPlane *plane = made != NULL ? playerPlaneOpen(mpv, handle) : NULL;
  if (plane == NULL) {
    mpv->terminateDestroy(handle);
    free(made);
    return PLAYER_ERROR_OUT_OF_MEMORY;
  }
  made->mpv = mpv;
  made->handle = handle;
  made->plane = plane;
  made->state = PLAYER_STATE_IDLE;
  pthread_mutex_init(&made->mutex, NULL);
  playerObserve(made);
  if (pthread_create(&made->events, NULL, playerFollowEvents, made) != 0) {
    playerPlaneClose(plane);
    mpv->terminateDestroy(handle);
    free(made);
    return PLAYER_ERROR_OUT_OF_MEMORY;
  }
  *player = made;
  return PLAYER_ERROR_NONE;
}

int player_destroy(player_h player) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  pthread_mutex_lock(&player->mutex);
  player->closing = true;
  pthread_mutex_unlock(&player->mutex);
  player->mpv->wakeup(player->handle);
  pthread_join(player->events, NULL);
  playerPlaneClose(player->plane);
  player->mpv->terminateDestroy(player->handle);
  pthread_mutex_destroy(&player->mutex);
  free(player->uri);
  free(player);
  return PLAYER_ERROR_NONE;
}

int player_set_uri(player_h player, const char *uri) {
  if (player == NULL || uri == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) != PLAYER_STATE_IDLE) return PLAYER_ERROR_INVALID_STATE;
  free(player->uri);
  player->uri = strdup(uri);
  const char *clear[] = {"change-list", "http-header-fields", "clr", "", NULL};
  player->mpv->command(player->handle, clear);
  return player->uri != NULL ? PLAYER_ERROR_NONE : PLAYER_ERROR_OUT_OF_MEMORY;
}

/* FFmpeg reads `http_proxy` alone, whatever the scheme. */
static void useProxy(player_h player) {
  const char *proxy = NULL;
  if (strncmp(player->uri, "https://", strlen("https://")) == 0) {
    proxy = getenv("https_proxy");
    if (proxy == NULL) proxy = getenv("HTTPS_PROXY");
  }
  player->mpv->setPropertyString(player->handle, "http-proxy", proxy != NULL ? proxy : "");
}

int player_prepare_async(player_h player, player_prepared_cb callback, void *user_data) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (player->uri == NULL) return PLAYER_ERROR_INVALID_URI;
  pthread_mutex_lock(&player->mutex);
  bool idle = player->state == PLAYER_STATE_IDLE && !player->preparing;
  if (idle) {
    player->preparing = true;
    player->callbacks.prepared = callback;
    player->callbacks.preparedData = user_data;
  }
  uint64_t reply = PLAYER_LOAD_REPLY + ++player->load;
  pthread_mutex_unlock(&player->mutex);
  if (!idle) return PLAYER_ERROR_INVALID_STATE;
  useProxy(player);
  const char *open[] = {"loadfile", player->uri, "replace", NULL};
  return player->mpv->commandAsync(player->handle, reply, open) < 0 ? PLAYER_ERROR_INVALID_OPERATION
                                                                    : PLAYER_ERROR_NONE;
}

int player_unprepare(player_h player) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  pthread_mutex_lock(&player->mutex);
  ++player->load;
  player->state = PLAYER_STATE_IDLE;
  player->current = false;
  player->preparing = false;
  player->seeking = false;
  player->width = 0;
  player->height = 0;
  pthread_mutex_unlock(&player->mutex);
  playerSetFlag(player, "pause", true);
  player->mpv->setPropertyString(player->handle, "sid", "no");
  const char *stop[] = {"stop", NULL};
  player->mpv->command(player->handle, stop);
  return PLAYER_ERROR_NONE;
}

int player_get_state(player_h player, player_state_e *state) {
  if (player == NULL || state == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  *state = playerState(player);
  return PLAYER_ERROR_NONE;
}

static bool isSeeking(player_h player) {
  pthread_mutex_lock(&player->mutex);
  bool seeking = player->seeking;
  pthread_mutex_unlock(&player->mutex);
  return seeking;
}

int player_start(player_h player) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (!isPrepared(player)) return PLAYER_ERROR_INVALID_STATE;
  if (isSeeking(player)) return PLAYER_ERROR_INVALID_OPERATION;
  setState(player, PLAYER_STATE_PLAYING);
  playerSetFlag(player, "pause", false);
  return PLAYER_ERROR_NONE;
}

int player_pause(player_h player) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) != PLAYER_STATE_PLAYING) return PLAYER_ERROR_INVALID_STATE;
  if (isSeeking(player)) return PLAYER_ERROR_INVALID_OPERATION;
  playerSetFlag(player, "pause", true);
  setState(player, PLAYER_STATE_PAUSED);
  return PLAYER_ERROR_NONE;
}

int player_stop(player_h player) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) < PLAYER_STATE_PLAYING) return PLAYER_ERROR_INVALID_STATE;
  playerSetFlag(player, "pause", true);
  setState(player, PLAYER_STATE_READY);
  return PLAYER_ERROR_NONE;
}

int player_set_play_position(
    player_h player, int milliseconds, bool accurate, player_seek_completed_cb callback, void *user_data) {
  if (player == NULL || milliseconds < 0) return PLAYER_ERROR_INVALID_PARAMETER;
  if (!isPrepared(player)) return PLAYER_ERROR_INVALID_STATE;
  pthread_mutex_lock(&player->mutex);
  bool busy = player->seeking;
  if (!busy) {
    player->seeking = true;
    player->callbacks.seeked = callback;
    player->callbacks.seekedData = user_data;
  }
  pthread_mutex_unlock(&player->mutex);
  if (busy) return PLAYER_ERROR_SEEK_FAILED;
  char seconds[32];
  snprintf(seconds, sizeof seconds, "%d.%03d", milliseconds / 1000, milliseconds % 1000);
  const char *seek[] = {"seek", seconds, accurate ? "absolute+exact" : "absolute+keyframes", NULL};
  player->mpv->commandAsync(player->handle, PLAYER_SEEK_REPLY, seek);
  return PLAYER_ERROR_NONE;
}

int player_get_play_position(player_h player, int *milliseconds) {
  if (player == NULL || milliseconds == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (!isPrepared(player)) return PLAYER_ERROR_INVALID_STATE;
  *milliseconds = (int)(playerNumber(player, "time-pos", 0) * 1000 + 0.5);
  return PLAYER_ERROR_NONE;
}
