#pragma once

#include "../views/PixelGeometry.h"

#include "include/core/SkCanvas.h"

#include <SDL3/SDL_video.h>

namespace rnwebos {

/// What SDL makes a window with no title bar and no borders with, besides its size.
SDL_WindowFlags bareWindowFlags();

/// Gives `window` the round corners and the shadow the system gives the others.
void dressBareWindow(SDL_Window *window);

/// Cuts the corners out of a picture of `size` pixels, `scale` to a point,
/// where the system leaves that to the program.
void cutCorners(SkCanvas &canvas, PixelSize size, float scale);

} // namespace rnwebos
