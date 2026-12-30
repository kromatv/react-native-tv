#include "ComputerSession.h"

#include "AppPaths.h"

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
      suspend_(std::move(woke)),
      nowPlaying_(appPaths().cache) {
  pointer.scrollByDragging();
}

bool ComputerSession::handleEvent(const SDL_Event &event) {
  pace_.handleEvent(event);
  cursor_.handleEvent(event);
  return nowPlaying_.handleEvent(event) || gamepad_.handleEvent(event);
}

void ComputerSession::focused() {
  gamepad_.wake();
}

void ComputerSession::releaseKeys() {
  gamepad_.releaseAll();
}

} // namespace rnwebos
