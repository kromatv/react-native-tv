#include "MediaKeyOnce.h"

namespace rnwebos {

namespace {

constexpr std::chrono::milliseconds kSamePress{400};

bool isMediaKey(SDL_Scancode key) {
  return key >= SDL_SCANCODE_MEDIA_PLAY && key <= SDL_SCANCODE_MEDIA_PLAY_PAUSE;
}

} // namespace

bool MediaKeyOnce::panelHad(const SDL_Event &event, Clock::time_point now) {
  if (event.type == SDL_EVENT_KEY_UP && event.key.scancode == dropped_) {
    dropped_ = SDL_SCANCODE_UNKNOWN;
    return true;
  }
  if (event.type != SDL_EVENT_KEY_DOWN || !isMediaKey(event.key.scancode)) return false;
  if (now - panel_ < kSamePress) {
    dropped_ = event.key.scancode;
    return true;
  }
  window_ = now;
  return false;
}

bool MediaKeyOnce::windowHad(Clock::time_point now) {
  if (now - window_ < kSamePress) return true;
  panel_ = now;
  return false;
}

} // namespace rnwebos
