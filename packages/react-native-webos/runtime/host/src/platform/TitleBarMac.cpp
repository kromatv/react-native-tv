#include "TitleBar.h"

#include <SDL3/SDL_properties.h>

#include <AppKit/AppKit.h>

namespace rnwebos {

void dressTitleBar(SDL_Window *window, ColorScheme scheme) {
  NSWindow *dressed = (__bridge NSWindow *)SDL_GetPointerProperty(SDL_GetWindowProperties(window),
                                                                  SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
  dressed.appearance = [NSAppearance appearanceNamed:scheme == ColorScheme::Dark ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua];
}

} // namespace rnwebos
