#include "TitleBar.h"

#include <SDL3/SDL_properties.h>

#include <windows.h>

#include <dwmapi.h>

namespace rnwebos {

void dressTitleBar(SDL_Window *window, ColorScheme scheme) {
  auto *handle = static_cast<HWND>(SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
  const BOOL isDark = scheme == ColorScheme::Dark ? TRUE : FALSE;
  DwmSetWindowAttribute(handle, DWMWA_USE_IMMERSIVE_DARK_MODE, &isDark, sizeof(isDark));
}

} // namespace rnwebos
