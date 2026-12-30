#include "ComputerKeys.h"

#include <doctest/doctest.h>

#include <cstdlib>
#include <string>

namespace rnwebos {

namespace {

std::string typed(SDL_Scancode scancode, SDL_Keymod modifiers = SDL_KMOD_NONE) {
  SDL_KeyboardEvent key{};
  key.scancode = scancode;
  key.mod = modifiers;
  return typedKey(key).value_or("nothing");
}

std::string eventOf(SDL_Scancode scancode) {
  const auto key = computerKeyFor(scancode);
  return key ? std::string(key->eventType) : "none";
}

struct StartedBySteam {
  StartedBySteam() {
    setenv("SteamGameId", "1", 1);
  }
  ~StartedBySteam() {
    unsetenv("SteamGameId");
  }
};

} // namespace

TEST_CASE("typedKey names what a key writes") {
  CHECK(typed(SDL_SCANCODE_A) == "a");
  CHECK(typed(SDL_SCANCODE_A, SDL_KMOD_LSHIFT) == "A");
  CHECK(typed(SDL_SCANCODE_7) == "7");
  CHECK(typed(SDL_SCANCODE_SPACE) == " ");
  CHECK(typed(SDL_SCANCODE_BACKSPACE) == "Backspace");
}

TEST_CASE("typedKey says nothing for a key that writes nothing") {
  CHECK(typed(SDL_SCANCODE_UP) == "nothing");
  CHECK(typed(SDL_SCANCODE_RETURN) == "nothing");
  CHECK(typed(SDL_SCANCODE_ESCAPE) == "nothing");
  CHECK(typed(SDL_SCANCODE_DELETE) == "nothing");
  CHECK(typed(SDL_SCANCODE_LSHIFT) == "nothing");
  CHECK(typed(SDL_SCANCODE_F5) == "nothing");
}

TEST_CASE("typedKey says nothing for a shortcut, and AltGr is none") {
  CHECK(typed(SDL_SCANCODE_A, SDL_KMOD_LCTRL) == "nothing");
  CHECK(typed(SDL_SCANCODE_A, SDL_KMOD_LGUI) == "nothing");
  CHECK(typed(SDL_SCANCODE_A, SDL_KMOD_LALT) == "nothing");
  CHECK(typed(SDL_SCANCODE_A, SDL_KMOD_LCTRL | SDL_KMOD_RALT) != "nothing");
}

TEST_CASE("computerKeyFor plays and pauses with Space") {
  CHECK(eventOf(SDL_SCANCODE_SPACE) == "playPause");
  CHECK(eventOf(SDL_SCANCODE_E) == "none");
}

TEST_CASE_FIXTURE(StartedBySteam, "Space and E are the buttons A and B where Steam types them, and write nothing") {
  CHECK(eventOf(SDL_SCANCODE_SPACE) == "select");
  CHECK(eventOf(SDL_SCANCODE_E) == "back");
  CHECK(typed(SDL_SCANCODE_SPACE) == "nothing");
  CHECK(typed(SDL_SCANCODE_E) == "nothing");
  CHECK(typed(SDL_SCANCODE_A) == "a");
}

} // namespace rnwebos
