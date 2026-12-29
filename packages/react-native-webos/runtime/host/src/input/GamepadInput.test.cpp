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

/// A controller SDL makes up, plugged in while the app runs.
struct PluggedPad : Pad {
  PluggedPad() {
    SDL_VirtualJoystickDesc description;
    SDL_INIT_INTERFACE(&description);
    description.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    description.naxes = SDL_GAMEPAD_AXIS_COUNT;
    description.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    id = SDL_AttachVirtualJoystick(&description);
    REQUIRE(id != 0);
    pump();
    joystick = SDL_OpenJoystick(id);
    REQUIRE(joystick != nullptr);
  }
  ~PluggedPad() {
    SDL_CloseJoystick(joystick);
    if (SDL_IsJoystickVirtual(id)) SDL_DetachVirtualJoystick(id);
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
  }
  PluggedPad(const PluggedPad &) = delete;
  PluggedPad &operator=(const PluggedPad &) = delete;

  void hold(SDL_GamepadButton button, bool down) {
    SDL_SetJoystickVirtualButton(joystick, button, down);
    input.wake();
    pump();
  }

  void pump() {
    SDL_UpdateGamepads();
    SDL_Event event;
    while (SDL_PeepEvents(&event, 1, SDL_GETEVENT, SDL_EVENT_FIRST, SDL_EVENT_LAST) > 0) input.handleEvent(event);
  }

  SDL_JoystickID id{0};
  SDL_Joystick *joystick{nullptr};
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

TEST_CASE_FIXTURE(Pad, "every button a television has a key for presses it") {
  const std::vector<std::pair<SDL_GamepadButton, SDL_Scancode>> meanings{
      {SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_SCANCODE_UP},
      {SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_SCANCODE_LEFT},
      {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_SCANCODE_RIGHT},
      {SDL_GAMEPAD_BUTTON_BACK, SDL_SCANCODE_ESCAPE},
      {SDL_GAMEPAD_BUTTON_WEST, SDL_SCANCODE_MEDIA_PLAY_PAUSE},
      {SDL_GAMEPAD_BUTTON_START, SDL_SCANCODE_MEDIA_PLAY_PAUSE},
      {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_SCANCODE_MEDIA_REWIND},
      {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_SCANCODE_MEDIA_FAST_FORWARD}};
  for (const auto &[held, key] : meanings) {
    keys.clear();

    button(held, true);
    button(held, false);

    CHECK(keys == std::vector<Key>{{key, true}, {key, false}});
  }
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

TEST_CASE_FIXTURE(Pad, "a stick that turns past a corner changes arrow without going back to the middle") {
  axis(SDL_GAMEPAD_AXIS_LEFTX, -20'000);
  axis(SDL_GAMEPAD_AXIS_LEFTX, -21'000);
  axis(SDL_GAMEPAD_AXIS_LEFTY, 30'000);

  CHECK(keys == std::vector<Key>{{SDL_SCANCODE_LEFT, true}, {SDL_SCANCODE_LEFT, false}, {SDL_SCANCODE_DOWN, true}});
}

TEST_CASE_FIXTURE(Pad, "the triggers seek, and the right stick does nothing") {
  axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 30'000);
  axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 12'000);
  axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0);
  axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 30'000);
  axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 0);
  axis(SDL_GAMEPAD_AXIS_RIGHTY, 30'000);

  CHECK(
      keys == std::vector<Key>{
                  {SDL_SCANCODE_MEDIA_FAST_FORWARD, true},
                  {SDL_SCANCODE_MEDIA_FAST_FORWARD, false},
                  {SDL_SCANCODE_MEDIA_REWIND, true},
                  {SDL_SCANCODE_MEDIA_REWIND, false}});
}

TEST_CASE_FIXTURE(Pad, "releaseAll lets go of every key held") {
  button(SDL_GAMEPAD_BUTTON_SOUTH, true);
  axis(SDL_GAMEPAD_AXIS_LEFTY, 30'000);
  keys.clear();

  input.releaseAll();

  CHECK(keys.size() == 2);
  for (const auto &[key, down] : keys) CHECK_FALSE(down);
}

TEST_CASE_FIXTURE(PluggedPad, "a controller plugged in while the app runs presses keys, until it is unplugged") {
  hold(SDL_GAMEPAD_BUTTON_SOUTH, true);
  CHECK(keys == std::vector<Key>{{SDL_SCANCODE_RETURN, true}});

  SDL_DetachVirtualJoystick(id);
  pump();

  CHECK(keys == std::vector<Key>{{SDL_SCANCODE_RETURN, true}, {SDL_SCANCODE_RETURN, false}});
}

TEST_CASE_FIXTURE(Pad, "a controller that is gone before it opens is passed over") {
  SDL_Event event{};
  event.type = SDL_EVENT_GAMEPAD_ADDED;
  event.gdevice.which = 4242;

  CHECK(input.handleEvent(event));
  CHECK(keys.empty());
}

TEST_CASE_FIXTURE(Pad, "an event that came from no controller is not taken") {
  SDL_Event event{};
  event.type = SDL_EVENT_KEY_DOWN;

  CHECK_FALSE(input.handleEvent(event));
}

} // namespace rnwebos
