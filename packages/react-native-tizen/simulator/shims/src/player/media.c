#include "player_state.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The property `field` of the media's track `entry`, for the caller to free
 * with free(), or NULL. */
static char *trackText(player_h player, int entry, const char *field) {
  char name[64];
  snprintf(name, sizeof name, "track-list/%d/%s", entry, field);
  char *value = player->mpv->getPropertyString(player->handle, name);
  if (value == NULL) return NULL;
  char *copy = strdup(value);
  player->mpv->free(value);
  return copy;
}

static bool trackIs(player_h player, int entry, const char *field, const char *expected) {
  char *value = trackText(player, entry, field);
  bool is = value != NULL && strcmp(value, expected) == 0;
  free(value);
  return is;
}

static const char *mpvType(player_stream_type_e type) {
  switch (type) {
    case PLAYER_STREAM_TYPE_AUDIO:
      return "audio";
    case PLAYER_STREAM_TYPE_VIDEO:
      return "video";
    case PLAYER_STREAM_TYPE_TEXT:
      return "sub";
    default:
      return "";
  }
}

/* Where the track `index` of `type` is in mpv's list of every track, or -1;
 * `count`, when given, gets how many of the type there are. */
static int trackEntry(player_h player, player_stream_type_e type, int index, int *count) {
  int found = -1;
  int seen = 0;
  int total = (int)playerNumber(player, "track-list/count", 0);
  for (int entry = 0; entry < total; ++entry) {
    if (!trackIs(player, entry, "type", mpvType(type))) continue;
    if (seen++ == index) found = entry;
  }
  if (count != NULL) *count = seen;
  return found;
}

int player_get_track_count(player_h player, player_stream_type_e type, int *count) {
  if (player == NULL || count == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) < PLAYER_STATE_READY) return PLAYER_ERROR_INVALID_STATE;
  trackEntry(player, type, -1, count);
  return PLAYER_ERROR_NONE;
}

int player_get_current_track(player_h player, player_stream_type_e type, int *index) {
  if (player == NULL || index == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) < PLAYER_STATE_READY) return PLAYER_ERROR_INVALID_STATE;
  int count = 0;
  trackEntry(player, type, -1, &count);
  for (int i = 0; i < count; ++i) {
    if (!trackIs(player, trackEntry(player, type, i, NULL), "selected", "yes")) continue;
    *index = i;
    return PLAYER_ERROR_NONE;
  }
  return PLAYER_ERROR_INVALID_OPERATION;
}

int player_get_track_language_code(player_h player, player_stream_type_e type, int index, char **code) {
  if (player == NULL || code == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) < PLAYER_STATE_READY) return PLAYER_ERROR_INVALID_STATE;
  int entry = trackEntry(player, type, index, NULL);
  if (entry < 0) return PLAYER_ERROR_INVALID_PARAMETER;
  *code = trackText(player, entry, "lang");
  if (*code == NULL) *code = strdup("und");
  return PLAYER_ERROR_NONE;
}

int player_select_track(player_h player, player_stream_type_e type, int index) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) < PLAYER_STATE_READY) return PLAYER_ERROR_INVALID_STATE;
  if (type != PLAYER_STREAM_TYPE_AUDIO && type != PLAYER_STREAM_TYPE_TEXT) return PLAYER_ERROR_INVALID_PARAMETER;
  int entry = trackEntry(player, type, index, NULL);
  char *id = entry < 0 ? NULL : trackText(player, entry, "id");
  if (id == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  int selected =
      player->mpv->setPropertyString(player->handle, type == PLAYER_STREAM_TYPE_AUDIO ? "aid" : "sid", id);
  free(id);
  return selected < 0 ? PLAYER_ERROR_INVALID_OPERATION : PLAYER_ERROR_NONE;
}

int player_get_video_size(player_h player, int *width, int *height) {
  if (player == NULL || width == NULL || height == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) < PLAYER_STATE_READY) return PLAYER_ERROR_INVALID_STATE;
  *width = (int)playerNumber(player, "dwidth", playerNumber(player, "current-tracks/video/demux-w", 0));
  *height = (int)playerNumber(player, "dheight", playerNumber(player, "current-tracks/video/demux-h", 0));
  return PLAYER_ERROR_NONE;
}

int player_get_video_stream_info(player_h player, int *fps, int *bit_rate) {
  if (player == NULL || fps == NULL || bit_rate == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) < PLAYER_STATE_READY) return PLAYER_ERROR_INVALID_STATE;
  *fps = (int)lround(playerNumber(player, "container-fps", 0));
  *bit_rate = (int)playerNumber(player, "current-tracks/video/demux-bitrate", 0);
  return PLAYER_ERROR_NONE;
}

static char *codecOf(player_h player, const char *property) {
  char *value = player->mpv->getPropertyString(player->handle, property);
  if (value == NULL) return strdup("");
  char *copy = strdup(value);
  player->mpv->free(value);
  return copy;
}

int player_get_codec_info(player_h player, char **audio_codec, char **video_codec) {
  if (player == NULL || audio_codec == NULL || video_codec == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) < PLAYER_STATE_READY) return PLAYER_ERROR_INVALID_STATE;
  *audio_codec = codecOf(player, "current-tracks/audio/codec");
  *video_codec = codecOf(player, "current-tracks/video/codec");
  return PLAYER_ERROR_NONE;
}

int player_get_duration(player_h player, int *milliseconds) {
  if (player == NULL || milliseconds == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) < PLAYER_STATE_READY) return PLAYER_ERROR_INVALID_STATE;
  *milliseconds = (int)lround(playerNumber(player, "duration", 0) * 1000);
  return PLAYER_ERROR_NONE;
}

int player_get_streaming_download_progress(player_h player, int *start, int *end) {
  if (player == NULL || start == NULL || end == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) < PLAYER_STATE_READY) return PLAYER_ERROR_INVALID_STATE;
  double duration = playerNumber(player, "duration", 0);
  double cached = playerNumber(player, "demuxer-cache-time", 0);
  *start = 0;
  *end = duration > 0 ? (int)fmin(100, cached / duration * 100) : 0;
  return PLAYER_ERROR_NONE;
}
