#include "GamepadInput.h"

#include "../threading/MainLoop.test.h"

#include <SDL3/SDL.h>
#include <doctest/doctest.h>

#include <utility>
#include <vector>

namespace rnwebos {

namespace {

using Key = std::pair<SDL_Scancode, bool>;

struct Pad {
  void button(SDL_GamepadButton button, bool down) {
    SDL_Event event{};
    event.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
    event.gbutton.button = static_cast<Uint8>(button);
    input.handleEvent(event);
  }

  void axis(SDL_GamepadAxis axis, Sint16 value) {
    SDL_Event event{};
    event.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
    event.gaxis.axis = static_cast<Uint8>(axis);
    event.gaxis.value = value;
    input.handleEvent(event);
  }

  const testing::MainLoopScope mainLoop;
  std::vector<Key> keys;
  GamepadInput input{[this](const SDL_KeyboardEvent &key) { keys.emplace_back(key.scancode, key.down); }};
};

} // namespace

TEST_CASE_FIXTURE(Pad, "a controller's buttons are the remote's keys") {
  button(SDL_GAMEPAD_BUTTON_DPAD_DOWN, true);
  button(SDL_GAMEPAD_BUTTON_DPAD_DOWN, false);
  button(SDL_GAMEPAD_BUTTON_SOUTH, true);
  button(SDL_GAMEPAD_BUTTON_SOUTH, false);
  button(SDL_GAMEPAD_BUTTON_EAST, true);
  button(SDL_GAMEPAD_BUTTON_EAST, false);

  CHECK(
      keys == std::vector<Key>{
                  {SDL_SCANCODE_DOWN, true},
                  {SDL_SCANCODE_DOWN, false},
                  {SDL_SCANCODE_RETURN, true},
                  {SDL_SCANCODE_RETURN, false},
                  {SDL_SCANCODE_ESCAPE, true},
                  {SDL_SCANCODE_ESCAPE, false}});
}

TEST_CASE_FIXTURE(Pad, "a button with no meaning on a television presses nothing") {
  button(SDL_GAMEPAD_BUTTON_LEFT_STICK, true);
  button(SDL_GAMEPAD_BUTTON_LEFT_STICK, false);

  CHECK(keys.empty());
}

TEST_CASE_FIXTURE(Pad, "the stick is one arrow at a time, held until it is near the middle") {
  axis(SDL_GAMEPAD_AXIS_LEFTX, 20'000);
  axis(SDL_GAMEPAD_AXIS_LEFTX, 13'000);
  CHECK(keys == std::vector<Key>{{SDL_SCANCODE_RIGHT, true}});

  axis(SDL_GAMEPAD_AXIS_LEFTY, -30'000);
  axis(SDL_GAMEPAD_AXIS_LEFTY, 0);
  axis(SDL_GAMEPAD_AXIS_LEFTX, 0);

  CHECK(
      keys == std::vector<Key>{
                  {SDL_SCANCODE_RIGHT, true},
                  {SDL_SCANCODE_RIGHT, false},
                  {SDL_SCANCODE_UP, true},
                  {SDL_SCANCODE_UP, false}});
}

TEST_CASE_FIXTURE(Pad, "the triggers seek, and the right stick does nothing") {
  axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 30'000);
  axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0);
  axis(SDL_GAMEPAD_AXIS_RIGHTY, 30'000);

  CHECK(keys == std::vector<Key>{{SDL_SCANCODE_MEDIA_FAST_FORWARD, true}, {SDL_SCANCODE_MEDIA_FAST_FORWARD, false}});
}

TEST_CASE_FIXTURE(Pad, "releaseAll lets go of every key held") {
  button(SDL_GAMEPAD_BUTTON_SOUTH, true);
  axis(SDL_GAMEPAD_AXIS_LEFTY, 30'000);
  keys.clear();

  input.releaseAll();

  CHECK(keys.size() == 2);
  for (const auto &[key, down] : keys) CHECK_FALSE(down);
}

TEST_CASE_FIXTURE(Pad, "an event that came from no controller is not taken") {
  SDL_Event event{};
  event.type = SDL_EVENT_KEY_DOWN;

  CHECK_FALSE(input.handleEvent(event));
}

} // namespace rnwebos
