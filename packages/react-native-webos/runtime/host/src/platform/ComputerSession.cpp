#include "ComputerSession.h"

#include <utility>

namespace rnwebos {

ComputerSession::ComputerSession(RemotePresses &keys, PointerInput &pointer, std::function<void()> woke)
    : cursor_([&pointer] { pointer.pointerLeft(); }),
      gamepad_([&keys](const SDL_KeyboardEvent &key) {
        if (key.down) {
          keys.keyDown(key);
        } else {
          keys.keyUp(key);
        }
      }),
      awake_(GameModeAwake::ofThisSession()),
      suspend_(std::move(woke)) {
  pointer.scrollByDragging();
}

bool ComputerSession::handleEvent(const SDL_Event &event) {
  cursor_.handleEvent(event);
  return gamepad_.handleEvent(event);
}

void ComputerSession::focused() {
  gamepad_.wake();
}

void ComputerSession::releaseKeys() {
  gamepad_.releaseAll();
}

} // namespace rnwebos
