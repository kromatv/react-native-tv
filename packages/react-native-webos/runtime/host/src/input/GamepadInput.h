#pragma once

#include "../platform/MainLoop.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>

#include <functional>
#include <map>
#include <memory>

namespace rnwebos {

/// Turns a game controller into the remote's keys: the D-pad and the left stick
/// are the arrows, A is OK, B is Back, and the shoulders and triggers seek. Every
/// controller plugged in works, and Steam Input's virtual one is one of them.
/// Main thread only.
class GamepadInput final {
 public:
  /// Receives each key down and up, as a keyboard would send it.
  using KeyHandler = std::function<void(const SDL_KeyboardEvent &key)>;

  explicit GamepadInput(KeyHandler onKey);
  ~GamepadInput();

  GamepadInput(const GamepadInput &) = delete;
  GamepadInput &operator=(const GamepadInput &) = delete;

  /// True when `event` came from a controller.
  bool handleEvent(const SDL_Event &event);
  /// Reads the controllers at once: the app is in front again.
  void wake();
  /// Lets go of every key a controller holds, for when the app may not see it.
  void releaseAll();

 private:
  struct PadCloser {
    void operator()(SDL_Gamepad *pad) const { SDL_CloseGamepad(pad); }
  };

  void poll();
  void open(SDL_JoystickID id);
  void press(int source, SDL_Scancode key);
  void release(int source);
  void moveStick(const SDL_GamepadAxisEvent &axis);
  void pullTrigger(const SDL_GamepadAxisEvent &axis);

  const KeyHandler onKey_;
  MainLoop::Id timer_{0};
  std::map<SDL_JoystickID, std::unique_ptr<SDL_Gamepad, PadCloser>> pads_;
  /// The key each button, stick or trigger holds down now.
  std::map<int, SDL_Scancode> held_;
  std::map<SDL_JoystickID, SDL_Point> sticks_;
};

} // namespace rnwebos
