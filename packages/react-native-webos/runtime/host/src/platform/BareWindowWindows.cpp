#include "BareWindow.h"

#include <SDL3/SDL_properties.h>

#include <windows.h>

#include <dwmapi.h>

namespace rnwebos {

SDL_WindowFlags bareWindowFlags() {
  return SDL_WINDOW_BORDERLESS;
}

// Windows 11 does, and Windows 10 has no round corners (docs/reference/windows-computer.md, section 2).
void dressBareWindow(SDL_Window *window) {
  auto *handle = static_cast<HWND>(SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
  const DWM_WINDOW_CORNER_PREFERENCE corners = DWMWCP_ROUND;
  DwmSetWindowAttribute(handle, DWMWA_WINDOW_CORNER_PREFERENCE, &corners, sizeof(corners));
}

void cutCorners(SkCanvas & /*canvas*/, PixelSize /*size*/, float /*scale*/) {
  // Windows cuts them.
}

} // namespace rnwebos
