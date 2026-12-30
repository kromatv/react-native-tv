#include "MediaKeyOnce.h"

#include <doctest/doctest.h>

namespace rnwebos {

namespace {

using namespace std::chrono_literals;

SDL_Event key(bool down, SDL_Scancode scancode = SDL_SCANCODE_MEDIA_PLAY_PAUSE) {
  SDL_Event event{};
  event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
  event.key.scancode = scancode;
  return event;
}

const auto kStart = MediaKeyOnce::Clock::now();

} // namespace

TEST_CASE("a media key the window had is not a button of the panel too, however fast it is pressed again") {
  MediaKeyOnce keys;

  for (const auto at : {kStart, kStart + 200ms}) {
    CHECK_FALSE(keys.panelHad(key(true), at));
    CHECK_FALSE(keys.panelHad(key(false), at + 50ms));
    CHECK(keys.windowHad(at + 5ms));
  }
}

TEST_CASE("a media key the panel had does not reach the app, neither down nor up") {
  MediaKeyOnce keys;

  CHECK_FALSE(keys.windowHad(kStart));

  CHECK(keys.panelHad(key(true), kStart + 5ms));
  CHECK(keys.panelHad(key(false), kStart + 90ms));
  CHECK_FALSE(keys.windowHad(kStart + 200ms));
}

TEST_CASE("other keys, and a media key long after, reach the app") {
  MediaKeyOnce keys;

  CHECK_FALSE(keys.windowHad(kStart));

  CHECK_FALSE(keys.panelHad(key(true, SDL_SCANCODE_LEFT), kStart + 5ms));
  CHECK_FALSE(keys.panelHad(key(true), kStart + 1s));
}

} // namespace rnwebos
