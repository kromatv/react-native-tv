#pragma once

#include <SDL3/SDL_video.h>

namespace rnwebos {

/// Keeps `window` in sight on every desktop of a Mac, over an app in full screen too.
void showOnEverySpace(SDL_Window *window);

} // namespace rnwebos
