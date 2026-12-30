#pragma once

#include <SDL3/SDL_video.h>

namespace rnwebos {

/// What an app draws itself in, as its `Appearance` says.
enum class ColorScheme { Dark, Light };

/// Gives the title bar of `window` the colors of an app in `scheme`, where a window has a say in it: on
/// Windows and on a Mac. Main thread only.
void dressTitleBar(SDL_Window *window, ColorScheme scheme);

} // namespace rnwebos
