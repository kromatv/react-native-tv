#include "PictureSpaces.h"

#include <SDL3/SDL_properties.h>

#import <AppKit/AppKit.h>

namespace rnwebos {

void showOnEverySpace(SDL_Window *window) {
  void *shown = SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
  NSWindow *panel = (__bridge NSWindow *)shown;
  panel.collectionBehavior |= NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorFullScreenAuxiliary;
}

} // namespace rnwebos
