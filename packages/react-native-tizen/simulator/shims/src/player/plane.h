#pragma once

#include "mpv.h"

#include <stdbool.h>
#include <stdint.h>

/* The part of the screen under the app's window that a player's pictures go
 * to, as on the video plane of a TV. mpv draws them in memory, on a thread of
 * the plane's own. Every call is safe on any thread. */
typedef struct PlayerPlane PlayerPlane;

/* NULL where libmpv cannot draw in memory. */
PlayerPlane *playerPlaneOpen(const MpvApi *mpv, MpvHandle *handle);
/* Before the player's mpv ends. */
void playerPlaneClose(PlayerPlane *plane);

bool playerPlaneIsVisible(PlayerPlane *plane);
void playerPlaneShow(PlayerPlane *plane, bool visible);
void playerPlanePlace(PlayerPlane *plane, int x, int y, int width, int height);

/* Draws the visible planes over `pixels`, `width` by `height`, `stride` pixels a line. */
void playerPlanesDraw(uint32_t *pixels, int stride, int width, int height);
