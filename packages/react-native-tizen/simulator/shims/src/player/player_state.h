#pragma once

#include "mpv.h"

#include <player.h>

#include <X11/Xlib.h>

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

/* The window under the app's that mpv draws in, standing in for a TV's video
 * plane. It has an X connection of its own, since the host creates and destroys
 * a player off the main loop. */
typedef struct {
  Display *display;
  Window window;
  bool visible;
} PlayerPlane;

/* What the event thread tells the host, each with the data it was set with. */
typedef struct {
  player_prepared_cb prepared;
  void *preparedData;
  player_seek_completed_cb seeked;
  void *seekedData;
  player_completed_cb completed;
  void *completedData;
  player_error_cb error;
  void *errorData;
  player_buffering_cb buffering;
  void *bufferingData;
  player_subtitle_updated_cb subtitle;
  void *subtitleData;
  player_video_stream_changed_cb video;
  void *videoData;
} PlayerCallbacks;

struct player_s {
  const MpvApi *mpv;
  MpvHandle *handle;
  pthread_t events;
  char *uri;
  PlayerPlane plane;

  /* Guards everything below, which the event thread shares. */
  pthread_mutex_t mutex;
  PlayerCallbacks callbacks;
  player_state_e state;
  /* Counts the loads; `current` once mpv is on the last of them, so that what
   * it still says of the source before is told apart. */
  uint64_t load;
  bool current;
  bool preparing;
  bool seeking;
  bool closing;
  int width;
  int height;
};

/* Added to a load's number in the reply its command asks for. */
#define PLAYER_LOAD_REPLY 1000
#define PLAYER_SEEK_REPLY 1

/* Follows mpv's events until the player closes. */
void *playerFollowEvents(void *player);
/* Asks mpv for the property changes playerFollowEvents tells the host of. */
void playerObserve(player_h player);

player_state_e playerState(player_h player);
/* The property `name` as a number, `missing` when mpv has none. */
double playerNumber(player_h player, const char *name, double missing);
void playerSetNumber(player_h player, const char *name, double value);
void playerSetFlag(player_h player, const char *name, bool value);

/* The error a TV without a decoder for the picture or the sound that mpv chose
 * gives, or PLAYER_ERROR_NONE. */
int playerCodecError(player_h player);

void playerPlaneClose(PlayerPlane *plane);
