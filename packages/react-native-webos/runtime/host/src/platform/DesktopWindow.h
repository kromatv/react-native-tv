#pragma once

#include "../HostConfig.h"
#include "WindowPlace.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_video.h>

#include <filesystem>

namespace rnwebos {

/// The app's window among the others of a computer's desktop: it opens where
/// its owner left it, and F11 or Alt and Enter make it fill the screen. Main
/// thread only.
class DesktopWindow final {
 public:
  /// Works out where the window opens, from `file` or in the middle of the
  /// main display. SDL's video has started.
  DesktopWindow(const WindowConfig &config, std::filesystem::path file);
  ~DesktopWindow();

  DesktopWindow(const DesktopWindow &) = delete;
  DesktopWindow &operator=(const DesktopWindow &) = delete;

  /// What SDL_CreateWindow makes the window with. It stays hidden until `show`.
  PixelSize size() const;
  SDL_WindowFlags flags() const;

  /// Puts `window`, which outlives this, in its place.
  void adopt(SDL_Window *window);
  /// Shows it, once there is a picture to show in it.
  void show();

  /// True when `event` was the window's own, and not the app's.
  bool handleEvent(const SDL_Event &event);
  /// Back on the app's first screen, which ends full screen at most: its owner closes a window.
  void backAtRoot();

 private:
  void leaveRoomForBorders();
  bool isFullscreen() const;
  void toggleFullscreen();
  void remember();

  const PixelSize minimum_;
  const std::filesystem::path file_;
  WindowPlace place_;
  bool isFirstStart_{false};
  SDL_Window *window_{nullptr};
  bool isShown_{false};
};

} // namespace rnwebos
