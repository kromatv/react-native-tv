#include "BareWindow.h"

#include <SDL3/SDL_properties.h>

#include <AppKit/AppKit.h>

namespace rnwebos {

// A Mac rounds the corners of a window with a title bar only, which this one then hides under its picture.
SDL_WindowFlags bareWindowFlags() {
  return 0;
}

void dressBareWindow(SDL_Window *window) {
  NSWindow *bare = (__bridge NSWindow *)SDL_GetPointerProperty(SDL_GetWindowProperties(window),
                                                               SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
  bare.styleMask |= NSWindowStyleMaskFullSizeContentView;
  bare.titlebarAppearsTransparent = YES;
  bare.titleVisibility = NSWindowTitleHidden;
  bare.movableByWindowBackground = NO;
  for (const NSWindowButton button : {NSWindowCloseButton, NSWindowMiniaturizeButton, NSWindowZoomButton}) {
    [bare standardWindowButton:button].hidden = YES;
  }
}

void cutCorners(SkCanvas & /*canvas*/, PixelSize /*size*/, float /*scale*/) {
  // The system cuts them.
}

} // namespace rnwebos
