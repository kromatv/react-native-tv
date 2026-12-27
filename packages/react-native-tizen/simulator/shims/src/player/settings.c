#include "player_state.h"

#include <stddef.h>
#include <stdio.h>

int player_set_volume(player_h player, float left, float right) {
  if (player == NULL || left < 0 || right < 0 || left > 1 || right > 1) return PLAYER_ERROR_INVALID_PARAMETER;
  playerSetNumber(player, "volume", (left > right ? left : right) * 100.0);
  return PLAYER_ERROR_NONE;
}

int player_set_mute(player_h player, bool muted) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  playerSetFlag(player, "mute", muted);
  return PLAYER_ERROR_NONE;
}

int player_set_looping(player_h player, bool looping) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  player->mpv->setPropertyString(player->handle, "loop-file", looping ? "inf" : "no");
  return PLAYER_ERROR_NONE;
}

int player_set_playback_rate(player_h player, float rate) {
  if (player == NULL || rate <= 0) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) < PLAYER_STATE_READY) return PLAYER_ERROR_INVALID_STATE;
  playerSetNumber(player, "speed", rate);
  return PLAYER_ERROR_NONE;
}

int player_set_streaming_buffering_time(player_h player, int prebuffer_ms, int rebuffer_ms) {
  (void)prebuffer_ms;
  (void)rebuffer_ms;
  return player == NULL ? PLAYER_ERROR_INVALID_PARAMETER : PLAYER_ERROR_NONE;
}

int player_set_max_adaptive_variant_limit(player_h player, int bandwidth, int width, int height) {
  (void)bandwidth;
  (void)width;
  (void)height;
  return player == NULL ? PLAYER_ERROR_INVALID_PARAMETER : PLAYER_ERROR_NONE;
}

static int addHeader(player_h player, const char *name, const char *value, int size) {
  if (player == NULL || value == NULL || size < 0) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerState(player) != PLAYER_STATE_IDLE) return PLAYER_ERROR_INVALID_STATE;
  char header[8192];
  int length = snprintf(header, sizeof header, "%s: %.*s", name, size, value);
  if (length < 0 || (size_t)length >= sizeof header) return PLAYER_ERROR_INVALID_PARAMETER;
  const char *append[] = {"change-list", "http-header-fields", "append", header, NULL};
  return player->mpv->command(player->handle, append) < 0 ? PLAYER_ERROR_INVALID_OPERATION : PLAYER_ERROR_NONE;
}

int player_set_streaming_cookie(player_h player, const char *cookie, int size) {
  return addHeader(player, "Cookie", cookie, size);
}

int player_set_streaming_user_agent(player_h player, const char *user_agent, int size) {
  return addHeader(player, "User-Agent", user_agent, size);
}
