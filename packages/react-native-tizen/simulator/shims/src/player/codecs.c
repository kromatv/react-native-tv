#include "player_state.h"

#include <stdlib.h>
#include <string.h>

/* Whether `codec`, by FFmpeg's name, is in RN_TIZEN_SIMULATOR_REFUSED_CODECS,
 * such as `dts,av1`: the ones the simulated TV has no decoder for. */
static bool isRefused(const char *codec) {
  const char *refused = getenv("RN_TIZEN_SIMULATOR_REFUSED_CODECS");
  char *entries = refused != NULL ? strdup(refused) : NULL;
  if (entries == NULL) return false;
  char *rest = NULL;
  const char *entry = strtok_r(entries, ",", &rest);
  while (entry != NULL && strcmp(entry, codec) != 0) entry = strtok_r(NULL, ",", &rest);
  bool found = entry != NULL;
  free(entries);
  return found;
}

static char *textOf(player_h player, const char *property) {
  char *value = player->mpv->getPropertyString(player->handle, property);
  char *copy = strdup(value != NULL ? value : "");
  if (value != NULL) player->mpv->free(value);
  return copy;
}

static bool plays(player_h player, const char *property) {
  char *codec = textOf(player, property);
  bool refused = codec != NULL && isRefused(codec);
  free(codec);
  return !refused;
}

/* H.264 with 10 bits a sample, which no Samsung TV lists. */
static bool isDeepH264(player_h player) {
  char *codec = textOf(player, "current-tracks/video/codec");
  char *pixels = textOf(player, "video-params/pixelformat");
  bool deep = codec != NULL && pixels != NULL && strcmp(codec, "h264") == 0 && strstr(pixels, "p10") != NULL;
  free(codec);
  free(pixels);
  return deep;
}

int playerCodecError(player_h player) {
  if (!plays(player, "current-tracks/video/codec") || isDeepH264(player)) {
    return PLAYER_ERROR_NOT_SUPPORTED_VIDEO_CODEC;
  }
  return plays(player, "current-tracks/audio/codec") ? PLAYER_ERROR_NONE : PLAYER_ERROR_NOT_SUPPORTED_AUDIO_CODEC;
}
