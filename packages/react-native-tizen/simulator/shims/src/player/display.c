#include "player_state.h"

#include <X11/Xutil.h>

#include <stdio.h>
#include <string.h>

/* At the bottom of the stack: a compositing manager shows it through what the
 * app's window left transparent. No window manager may move it, so it asks for
 * none. */
static bool openPlane(PlayerPlane *plane) {
  plane->display = XOpenDisplay(NULL);
  if (plane->display == NULL) return false;
  int screen = DefaultScreen(plane->display);
  XSetWindowAttributes attributes = {
      .override_redirect = True, .background_pixel = BlackPixel(plane->display, screen)};
  plane->window = XCreateWindow(
      plane->display,
      RootWindow(plane->display, screen),
      0,
      0,
      (unsigned)DisplayWidth(plane->display, screen),
      (unsigned)DisplayHeight(plane->display, screen),
      0,
      CopyFromParent,
      InputOutput,
      CopyFromParent,
      CWOverrideRedirect | CWBackPixel,
      &attributes);
  XSelectInput(plane->display, plane->window, 0);
  XSync(plane->display, False);
  return true;
}

static void showPlane(PlayerPlane *plane, bool visible) {
  plane->visible = visible;
  if (plane->display == NULL) return;
  if (visible) {
    XMapWindow(plane->display, plane->window);
    XLowerWindow(plane->display, plane->window);
  } else {
    XUnmapWindow(plane->display, plane->window);
  }
  XSync(plane->display, False);
}

void playerPlaneClose(PlayerPlane *plane) {
  if (plane->display == NULL) return;
  XDestroyWindow(plane->display, plane->window);
  XCloseDisplay(plane->display);
  memset(plane, 0, sizeof *plane);
}

int player_set_display(player_h player, player_display_type_e type, player_display_h display) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (type == PLAYER_DISPLAY_TYPE_NONE) return player_set_display_visible(player, false);
  if (display == NULL || type != PLAYER_DISPLAY_TYPE_OVERLAY) return PLAYER_ERROR_INVALID_PARAMETER;
  if (player->plane.display == NULL && !openPlane(&player->plane)) return PLAYER_ERROR_NOT_AVAILABLE;
  char window[32];
  snprintf(window, sizeof window, "%lu", player->plane.window);
  if (player->mpv->setPropertyString(player->handle, "wid", window) < 0) return PLAYER_ERROR_NOT_AVAILABLE;
  showPlane(&player->plane, true);
  return PLAYER_ERROR_NONE;
}

int player_set_display_mode(player_h player, player_display_mode_e mode) {
  if (player == NULL || mode >= PLAYER_DISPLAY_MODE_NUM) return PLAYER_ERROR_INVALID_PARAMETER;
  return mode == PLAYER_DISPLAY_MODE_DST_ROI ? PLAYER_ERROR_NONE : PLAYER_ERROR_NOT_AVAILABLE;
}

int player_set_display_roi_area(player_h player, int x, int y, int width, int height) {
  if (player == NULL || width <= 0 || height <= 0) return PLAYER_ERROR_INVALID_PARAMETER;
  PlayerPlane *plane = &player->plane;
  if (plane->display == NULL) return PLAYER_ERROR_INVALID_OPERATION;
  XMoveResizeWindow(plane->display, plane->window, x, y, (unsigned)width, (unsigned)height);
  XSync(plane->display, False);
  return PLAYER_ERROR_NONE;
}

int player_set_display_visible(player_h player, bool visible) {
  if (player == NULL) return PLAYER_ERROR_INVALID_PARAMETER;
  if (player->plane.visible != visible) showPlane(&player->plane, visible);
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
