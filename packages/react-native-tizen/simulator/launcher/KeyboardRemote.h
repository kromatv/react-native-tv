#pragma once

#include <SDL3/SDL_events.h>

namespace rntizen::simulator {

/// Sends the app what a key of this computer's keyboard stands for: the remote
/// button it maps to, else the text it types.
void sendAsRemote(const SDL_Event &event);

} // namespace rntizen::simulator
