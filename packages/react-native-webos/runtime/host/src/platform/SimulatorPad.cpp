#include "SimulatorPad.h"

#include "../logging/Log.h"
#include "MainLoop.h"

#include <SDL3/SDL.h>

#include <charconv>
#include <chrono>
#include <string>

namespace rnwebos {

namespace {

constexpr int kPressLength = 60;

SDL_Joystick *plugIn() {
  SDL_VirtualJoystickDesc pad;
  SDL_INIT_INTERFACE(&pad);
  pad.type = SDL_JOYSTICK_TYPE_GAMEPAD;
  pad.naxes = SDL_GAMEPAD_AXIS_COUNT;
  pad.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
  pad.name = "Simulated controller";
  return SDL_OpenJoystick(SDL_AttachVirtualJoystick(&pad));
}

int number(std::string_view text, int otherwise) {
  std::from_chars(text.data(), text.data() + text.size(), otherwise);
  return otherwise;
}

} // namespace

void runPadCommand(std::string_view command, std::string_view name, std::string_view value) {
  static SDL_Joystick *const pad = plugIn();
  const std::string wanted(name);
  if (command == "pad-axis") {
    if (const auto axis = SDL_GetGamepadAxisFromString(wanted.c_str()); axis != SDL_GAMEPAD_AXIS_INVALID) {
      SDL_SetJoystickVirtualAxis(pad, axis, static_cast<Sint16>(number(value, 0)));
    }
    return;
  }
  const auto button = SDL_GetGamepadButtonFromString(wanted.c_str());
  if (button == SDL_GAMEPAD_BUTTON_INVALID) return log(LogLevel::Warning, "A controller has no button named " + wanted);
  SDL_SetJoystickVirtualButton(pad, button, command != "pad-up");
  if (command != "pad-press") return;
  MainLoop::get().addTimer(std::chrono::milliseconds(number(value, kPressLength)), [button] {
    SDL_SetJoystickVirtualButton(pad, button, false);
  });
}

} // namespace rnwebos
