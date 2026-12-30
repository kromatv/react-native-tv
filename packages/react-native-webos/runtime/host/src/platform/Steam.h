#pragma once

#include <cstdlib>

namespace rnwebos {

/// Whether this is Steam's Game Mode, which has no desktop: it shows one app at a time, over the
/// whole screen (docs/reference/steam-deck.md, section 5).
inline bool isGameMode() {
  return std::getenv("GAMESCOPE_WAYLAND_DISPLAY") != nullptr;
}

/// Whether Steam started this program, and so types keys for a controller's buttons
/// (docs/reference/steam-deck.md, section 4).
inline bool isStartedBySteam() {
  return isGameMode() || std::getenv("SteamGameId") != nullptr;
}

} // namespace rnwebos
