#include "player_state.h"

#include <stdio.h>

int player_set_display(player_h player, player_display_type_e type, player_display_h display) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (type == PLAYER_DISPLAY_TYPE_NONE) return player_set_display_visible(player, false);
  if (display == NULL || type != PLAYER_DISPLAY_TYPE_OVERLAY) return PLAYER_ERROR_INVALID_PARAMETER;
  playerPlaneShow(player->plane, true);
  return PLAYER_ERROR_NONE;
}

int player_set_display_mode(player_h player, player_display_mode_e mode) {
  if (player == NULL || mode >= PLAYER_DISPLAY_MODE_NUM) return PLAYER_ERROR_INVALID_PARAMETER;
  return mode == PLAYER_DISPLAY_MODE_DST_ROI ? PLAYER_ERROR_NONE : PLAYER_ERROR_NOT_AVAILABLE;
}

int player_set_display_roi_area(player_h player, int x, int y, int width, int height) {
  if (player == NULL || width <= 0 || height <= 0) return PLAYER_ERROR_INVALID_PARAMETER;
  playerPlanePlace(player->plane, x, y, width, height);
  return PLAYER_ERROR_NONE;
}

int player_set_display_visible(player_h player, bool visible) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (playerPlaneIsVisible(player->plane) != visible) playerPlaneShow(player->plane, visible);
  return PLAYER_ERROR_NONE;
}

int player_set_video_roi_area(player_h player, double x_scale, double y_scale, double w_scale, double h_scale) {
  if (player == NULL || w_scale <= 0 || h_scale <= 0 || w_scale > 1 || h_scale > 1 || x_scale < 0 || y_scale < 0) {
    return PLAYER_ERROR_INVALID_PARAMETER;
  }
  int width = 0;
  int height = 0;
  player_get_video_size(player, &width, &height);
  char crop[64] = "";
  if (w_scale < 1 || h_scale < 1) {
    snprintf(
        crop,
        sizeof crop,
        "%dx%d+%d+%d",
        (int)(width * w_scale),
        (int)(height * h_scale),
        (int)(width * x_scale),
        (int)(height * y_scale));
  }
  player->mpv->setPropertyString(player->handle, "video-crop", crop);
  return PLAYER_ERROR_NONE;
}
