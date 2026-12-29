#include "GamepadInput.h"

#include "../logging/Log.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <format>
#include <optional>
#include <utility>

namespace rnwebos {

namespace {

// Past half its travel a stick points somewhere; it lets go nearer the middle,
// so a thumb resting on the edge does not press a key again and again.
constexpr int kStickPressed = 16'000;
constexpr int kStickReleased = 11'000;
constexpr int kTriggerPressed = 16'000;
constexpr int kTriggerReleased = 8'000;

// SDL's own loop asks a thousand times a second as long as one controller is
// open, which keeps a handheld's processor from ever sleeping.
constexpr std::chrono::milliseconds kReadPeriod{8};
constexpr std::chrono::milliseconds kSearchPeriod{1000};

constexpr int kStickSource = 1000;
constexpr int kTriggerSource = 2000;

std::optional<SDL_Scancode> keyOf(Uint8 button) {
  switch (button) {
    case SDL_GAMEPAD_BUTTON_DPAD_UP:
      return SDL_SCANCODE_UP;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
      return SDL_SCANCODE_DOWN;
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
      return SDL_SCANCODE_LEFT;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
      return SDL_SCANCODE_RIGHT;
    case SDL_GAMEPAD_BUTTON_SOUTH:
      return SDL_SCANCODE_RETURN;
    // Steam's desktop layout types these same keys: a press that comes both
    // ways is one key held down, and counts once.
    case SDL_GAMEPAD_BUTTON_EAST:
    case SDL_GAMEPAD_BUTTON_BACK:
      return SDL_SCANCODE_ESCAPE;
    case SDL_GAMEPAD_BUTTON_WEST:
    case SDL_GAMEPAD_BUTTON_START:
      return SDL_SCANCODE_MEDIA_PLAY_PAUSE;
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
      return SDL_SCANCODE_MEDIA_REWIND;
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
      return SDL_SCANCODE_MEDIA_FAST_FORWARD;
    default:
      return std::nullopt;
  }
}

SDL_Scancode directionOf(SDL_Point stick) {
  if (std::abs(stick.x) > std::abs(stick.y)) return stick.x < 0 ? SDL_SCANCODE_LEFT : SDL_SCANCODE_RIGHT;
  return stick.y < 0 ? SDL_SCANCODE_UP : SDL_SCANCODE_DOWN;
}

SDL_KeyboardEvent keyEvent(SDL_Scancode key, bool down) {
  SDL_KeyboardEvent event{};
  event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
  event.timestamp = SDL_GetTicksNS();
  event.scancode = key;
  event.key = SDL_GetKeyFromScancode(key, SDL_KMOD_NONE, false);
  event.down = down;
  return event;
}

} // namespace

GamepadInput::GamepadInput(KeyHandler onKey) : onKey_(std::move(onKey)) {
  // The window has no focus under Steam's own menu, and Steam keeps the
  // controller to itself there.
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
  SDL_SetHint(SDL_HINT_AUTO_UPDATE_JOYSTICKS, "0");
  if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
    log(LogLevel::Warning, std::format("No game controller will work: {}", SDL_GetError()));
    return;
  }
  poll();
}

GamepadInput::~GamepadInput() {
  MainLoop::get().removeTimer(timer_);
  pads_.clear();
  SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

bool GamepadInput::handleEvent(const SDL_Event &event) {
  switch (event.type) {
    case SDL_EVENT_GAMEPAD_ADDED:
      open(event.gdevice.which);
      return true;
    case SDL_EVENT_GAMEPAD_REMOVED:
      releaseAll();
      sticks_.erase(event.gdevice.which);
      pads_.erase(event.gdevice.which);
      return true;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
      if (const auto key = keyOf(event.gbutton.button)) press(event.gbutton.button, *key);
      return true;
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
      release(event.gbutton.button);
      return true;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
      moveStick(event.gaxis);
      pullTrigger(event.gaxis);
      return true;
    default:
      return false;
  }
}

void GamepadInput::poll() {
  SDL_UpdateGamepads();
  const bool isWatched = !pads_.empty() && SDL_GetKeyboardFocus() != nullptr;
  timer_ = MainLoop::get().addTimer(isWatched ? kReadPeriod : kSearchPeriod, [this] { poll(); });
}

void GamepadInput::wake() {
  MainLoop::get().removeTimer(timer_);
  poll();
}

void GamepadInput::open(SDL_JoystickID id) {
  if (pads_.contains(id)) return;
  std::unique_ptr<SDL_Gamepad, PadCloser> pad(SDL_OpenGamepad(id));
  if (pad == nullptr) {
    log(LogLevel::Warning, std::format("Cannot open a game controller: {}", SDL_GetError()));
    return;
  }
  const char *name = SDL_GetGamepadName(pad.get());
  log(LogLevel::Info, std::format("Game controller: {}", name != nullptr ? name : "unnamed"));
  pads_.emplace(id, std::move(pad));
  wake();
}

void GamepadInput::press(int source, SDL_Scancode key) {
  if (const auto held = held_.find(source); held != held_.end()) {
    if (held->second == key) return;
    release(source);
  }
  held_.emplace(source, key);
  onKey_(keyEvent(key, true));
}

void GamepadInput::release(int source) {
  const auto held = held_.extract(source);
  if (!held.empty()) onKey_(keyEvent(held.mapped(), false));
}

void GamepadInput::releaseAll() {
  while (!held_.empty()) release(held_.begin()->first);
}

void GamepadInput::moveStick(const SDL_GamepadAxisEvent &axis) {
  if (axis.axis != SDL_GAMEPAD_AXIS_LEFTX && axis.axis != SDL_GAMEPAD_AXIS_LEFTY) return;
  auto &stick = sticks_[axis.which];
  (axis.axis == SDL_GAMEPAD_AXIS_LEFTX ? stick.x : stick.y) = axis.value;
  const int reach = std::max(std::abs(stick.x), std::abs(stick.y));
  if (reach >= kStickPressed) {
    press(kStickSource, directionOf(stick));
  } else if (reach <= kStickReleased) {
    release(kStickSource);
  }
}

void GamepadInput::pullTrigger(const SDL_GamepadAxisEvent &axis) {
  const bool isLeft = axis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER;
  if (!isLeft && axis.axis != SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) return;
  const int source = kTriggerSource + axis.axis;
  if (axis.value >= kTriggerPressed) {
    press(source, isLeft ? SDL_SCANCODE_MEDIA_REWIND : SDL_SCANCODE_MEDIA_FAST_FORWARD);
  } else if (axis.value <= kTriggerReleased) {
    release(source);
  }
}

} // namespace rnwebos
