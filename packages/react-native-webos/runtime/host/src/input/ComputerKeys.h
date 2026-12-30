#pragma once

#include "RemoteKeyMap.h"

#include <SDL3/SDL_events.h>

#include <optional>
#include <string>

namespace rnwebos {

/// What a key of a computer's keyboard that no remote has does in an app.
std::optional<RemoteKey> computerKeyFor(SDL_Scancode scancode);

/// What `key` types with no text field to take it, in the words of React Native's `onKeyPress`:
/// a character, or `Backspace`. Nullopt for a key that types nothing, and for a shortcut.
std::optional<std::string> typedKey(const SDL_KeyboardEvent &key);

} // namespace rnwebos
