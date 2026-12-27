#include "player_state.h"

#include <stddef.h>

int player_set_completed_cb(player_h player, player_completed_cb callback, void *user_data) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  pthread_mutex_lock(&player->mutex);
  player->callbacks.completed = callback;
  player->callbacks.completedData = user_data;
  pthread_mutex_unlock(&player->mutex);
  return PLAYER_ERROR_NONE;
}

int player_unset_completed_cb(player_h player) {
  return player_set_completed_cb(player, NULL, NULL);
}

/* Nothing takes the simulator's decoder. */
int player_set_interrupted_cb(player_h player, player_interrupted_cb callback, void *user_data) {
  (void)callback;
  (void)user_data;
  return player == NULL ? PLAYER_ERROR_INVALID_PARAMETER : PLAYER_ERROR_NONE;
}

int player_unset_interrupted_cb(player_h player) {
  return player == NULL ? PLAYER_ERROR_INVALID_PARAMETER : PLAYER_ERROR_NONE;
}

int player_set_error_cb(player_h player, player_error_cb callback, void *user_data) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  pthread_mutex_lock(&player->mutex);
  player->callbacks.error = callback;
  player->callbacks.errorData = user_data;
  pthread_mutex_unlock(&player->mutex);
  return PLAYER_ERROR_NONE;
}

int player_unset_error_cb(player_h player) {
  return player_set_error_cb(player, NULL, NULL);
}

int player_set_buffering_cb(player_h player, player_buffering_cb callback, void *user_data) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  pthread_mutex_lock(&player->mutex);
  player->callbacks.buffering = callback;
  player->callbacks.bufferingData = user_data;
  pthread_mutex_unlock(&player->mutex);
  return PLAYER_ERROR_NONE;
}

int player_unset_buffering_cb(player_h player) {
  return player_set_buffering_cb(player, NULL, NULL);
}

int player_set_subtitle_updated_cb(player_h player, player_subtitle_updated_cb callback, void *user_data) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  pthread_mutex_lock(&player->mutex);
  player->callbacks.subtitle = callback;
  player->callbacks.subtitleData = user_data;
  pthread_mutex_unlock(&player->mutex);
  return PLAYER_ERROR_NONE;
}

int player_unset_subtitle_updated_cb(player_h player) {
  return player_set_subtitle_updated_cb(player, NULL, NULL);
}

int player_set_video_stream_changed_cb(player_h player, player_video_stream_changed_cb callback, void *user_data) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  pthread_mutex_lock(&player->mutex);
  player->callbacks.video = callback;
  player->callbacks.videoData = user_data;
  pthread_mutex_unlock(&player->mutex);
  return PLAYER_ERROR_NONE;
}

int player_unset_video_stream_changed_cb(player_h player) {
  return player_set_video_stream_changed_cb(player, NULL, NULL);
}
