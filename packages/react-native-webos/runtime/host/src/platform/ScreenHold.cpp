#include "ScreenHold.h"

#include "../logging/Log.h"

#include <SDL3/SDL.h>

#include <format>
#include <set>

namespace rnwebos {

namespace {

std::set<std::string, std::less<>> &reasons() {
  static std::set<std::string, std::less<>> all;
  return all;
}

// SDL's screen saver switch is the one the host answers the TV's screen saver
// requests from (platform/ScreenSaver.h). What SDL returns says only whether
// its video driver did something more, which webOS's does not.
void tellTheScreen() {
  if (SDL_WasInit(SDL_INIT_VIDEO) == 0) return;
  if (reasons().empty()) {
    SDL_EnableScreenSaver();
  } else {
    SDL_DisableScreenSaver();
  }
  log(LogLevel::Debug, std::format("Keep awake {} ({} reasons)", reasons().empty() ? "off" : "on", reasons().size()));
}

} // namespace

void holdScreen(const std::string &reason) {
  if (reasons().insert(reason).second) tellTheScreen();
}

void releaseScreen(const std::string &reason) {
  if (reasons().erase(reason) != 0) tellTheScreen();
}

} // namespace rnwebos
