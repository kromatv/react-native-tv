#define _GNU_SOURCE

#include "player_state.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

enum { WATCH_BUFFERING = 1, WATCH_END, WATCH_SUBTITLE };

void playerObserve(player_h player) {
  const MpvApi *mpv = player->mpv;
  mpv->observeProperty(player->handle, WATCH_BUFFERING, "paused-for-cache", MPV_FORMAT_FLAG);
  mpv->observeProperty(player->handle, WATCH_END, "eof-reached", MPV_FORMAT_FLAG);
  mpv->observeProperty(player->handle, WATCH_SUBTITLE, "sub-text", MPV_FORMAT_STRING);
}

static PlayerCallbacks callbacksOf(player_h player) {
  pthread_mutex_lock(&player->mutex);
  PlayerCallbacks callbacks = player->callbacks;
  pthread_mutex_unlock(&player->mutex);
  return callbacks;
}

static int errorOf(int mpvError) {
  switch (mpvError) {
    case MPV_ERROR_LOADING_FAILED:
      return PLAYER_ERROR_CONNECTION_FAILED;
    case MPV_ERROR_NOTHING_TO_PLAY:
    case MPV_ERROR_UNKNOWN_FORMAT:
      return PLAYER_ERROR_NOT_SUPPORTED_FILE;
    default:
      return PLAYER_ERROR_INVALID_OPERATION;
  }
}

static void failed(player_h player, int error) {
  pthread_mutex_lock(&player->mutex);
  player->state = PLAYER_STATE_IDLE;
  player->current = false;
  player->preparing = false;
  player->seeking = false;
  PlayerCallbacks callbacks = player->callbacks;
  pthread_mutex_unlock(&player->mutex);
  if (callbacks.error != NULL) callbacks.error(error, callbacks.errorData);
}

static void sought(player_h player) {
  pthread_mutex_lock(&player->mutex);
  bool wasSeeking = player->seeking;
  player->seeking = false;
  PlayerCallbacks callbacks = player->callbacks;
  player->callbacks.seeked = NULL;
  pthread_mutex_unlock(&player->mutex);
  if (wasSeeking && callbacks.seeked != NULL) callbacks.seeked(callbacks.seekedData);
}

static void replied(player_h player, const MpvEvent *event) {
  if (event->reply == PLAYER_SEEK_REPLY && event->error < 0) sought(player);
  if (event->reply < PLAYER_LOAD_REPLY) return;
  pthread_mutex_lock(&player->mutex);
  bool isLast = event->reply == PLAYER_LOAD_REPLY + player->load && player->preparing;
  if (isLast) player->current = event->error >= 0;
  pthread_mutex_unlock(&player->mutex);
  if (isLast && event->error < 0) failed(player, errorOf(event->error));
}

static void refused(player_h player, int error) {
  const char *stop[] = {"stop", NULL};
  failed(player, error);
  player->mpv->commandAsync(player->handle, 0, stop);
}

static bool isAwaited(player_h player) {
  pthread_mutex_lock(&player->mutex);
  bool awaited = player->current && player->preparing;
  pthread_mutex_unlock(&player->mutex);
  return awaited;
}

static void loaded(player_h player) {
  int error = isAwaited(player) ? playerCodecError(player) : PLAYER_ERROR_NONE;
  if (error != PLAYER_ERROR_NONE) {
    refused(player, error);
    return;
  }
  pthread_mutex_lock(&player->mutex);
  bool isReady = player->current && player->preparing;
  if (isReady) {
    player->preparing = false;
    player->state = PLAYER_STATE_READY;
  }
  PlayerCallbacks callbacks = player->callbacks;
  pthread_mutex_unlock(&player->mutex);
  if (isReady && callbacks.prepared != NULL) callbacks.prepared(callbacks.preparedData);
}

static void ended(player_h player, const MpvEndFile *end) {
  pthread_mutex_lock(&player->mutex);
  bool isCurrent = player->current;
  pthread_mutex_unlock(&player->mutex);
  if (isCurrent && end->reason == MPV_END_FILE_REASON_ERROR) failed(player, errorOf(end->error));
}

static void videoChanged(player_h player) {
  int error = playerState(player) >= PLAYER_STATE_READY ? playerCodecError(player) : PLAYER_ERROR_NONE;
  if (error != PLAYER_ERROR_NONE) {
    refused(player, error);
    return;
  }
  int width = (int)playerNumber(player, "dwidth", 0);
  int height = (int)playerNumber(player, "dheight", 0);
  if (width <= 0 || height <= 0) return;
  pthread_mutex_lock(&player->mutex);
  bool changed = player->state >= PLAYER_STATE_READY && (width != player->width || height != player->height);
  if (changed) {
    player->width = width;
    player->height = height;
  }
  PlayerCallbacks callbacks = player->callbacks;
  pthread_mutex_unlock(&player->mutex);
  if (!changed || callbacks.video == NULL) return;
  int fps = (int)lround(playerNumber(player, "container-fps", 0));
  callbacks.video(width, height, fps, (int)playerNumber(player, "video-bitrate", 0), callbacks.videoData);
}

static void subtitleChanged(player_h player, char *text) {
  PlayerCallbacks callbacks = callbacksOf(player);
  if (callbacks.subtitle == NULL || text[0] == '\0') return;
  double left = playerNumber(player, "sub-end", 0) - playerNumber(player, "time-pos", 0);
  callbacks.subtitle(left > 0 ? (unsigned long)(left * 1000) : 0, text, callbacks.subtitleData);
}

static void changed(player_h player, const MpvEvent *event) {
  const MpvProperty *property = event->data;
  if (property->format == MPV_FORMAT_NONE || playerState(player) < PLAYER_STATE_READY) return;
  if (event->reply == WATCH_SUBTITLE) {
    subtitleChanged(player, *(char **)property->data);
    return;
  }
  bool value = *(int *)property->data != 0;
  PlayerCallbacks callbacks = callbacksOf(player);
  if (event->reply == WATCH_BUFFERING && callbacks.buffering != NULL) {
    callbacks.buffering(value ? 0 : 100, callbacks.bufferingData);
  }
  if (event->reply == WATCH_END && value && callbacks.completed != NULL) callbacks.completed(callbacks.completedData);
}

static bool isClosing(player_h player) {
  pthread_mutex_lock(&player->mutex);
  bool closing = player->closing;
  pthread_mutex_unlock(&player->mutex);
  return closing;
}

static void nameThisThread(const char *name) {
#ifdef __APPLE__
  pthread_setname_np(name);
#else
  pthread_setname_np(pthread_self(), name);
#endif
}

void *playerFollowEvents(void *data) {
  player_h player = data;
  nameThisThread("player-events");
  while (true) {
    const MpvEvent *event = player->mpv->waitEvent(player->handle, -1);
    if (isClosing(player)) return NULL;
    switch (event->id) {
      case MPV_EVENT_COMMAND_REPLY:
        replied(player, event);
        break;
      case MPV_EVENT_FILE_LOADED:
        loaded(player);
        break;
      case MPV_EVENT_END_FILE:
        ended(player, event->data);
        break;
      case MPV_EVENT_VIDEO_RECONFIG:
        videoChanged(player);
        break;
      case MPV_EVENT_PLAYBACK_RESTART:
        sought(player);
        break;
      case MPV_EVENT_PROPERTY_CHANGE:
        changed(player, event);
        break;
      default:
        break;
    }
  }
}
