#pragma once

#include "../input/GamepadInput.h"
#include "../input/PointerInput.h"
#include "../input/RemotePresses.h"
#if defined(__linux__)
#include "GameModeAwake.h"
#endif
#include "FramePace.h"
#include "IdleCursor.h"
#include "NowPlayingWatch.h"
#include "SuspendWatch.h"

#include <functional>
#include <memory>

namespace rnwebos {

/// What an app has on a computer and not on a television: game
/// controllers, fingers and a mouse whose cursor hides, a screen the computer
/// would dim, a sleep to come back from, and a panel that shows what plays.
/// Main thread only.
class ComputerSession final {
 public:
  /// `keys` gets what a controller presses. `woke` runs when the computer
  /// comes back from sleep.
  ComputerSession(RemotePresses &keys, PointerInput &pointer, std::function<void()> woke);

  ComputerSession(const ComputerSession &) = delete;
  ComputerSession &operator=(const ComputerSession &) = delete;

  /// True when `event` came from a controller, or is not for the app.
  bool handleEvent(const SDL_Event &event);
  /// The app is in front again.
  void focused();
  /// Lets go of every key a controller holds, for when the app may not see it.
  void releaseKeys();

 private:
  FramePace pace_;
  IdleCursor cursor_;
  GamepadInput gamepad_;
#if defined(__linux__)
  const std::unique_ptr<GameModeAwake> awake_ = GameModeAwake::ofThisSession();
#endif
  const SuspendWatch suspend_;
  NowPlayingWatch nowPlaying_;
};

} // namespace rnwebos
