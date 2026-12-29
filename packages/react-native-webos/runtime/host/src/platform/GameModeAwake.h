#pragma once

#include "MainLoop.h"

#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace rnwebos {

/// Keeps a Steam Deck's screen on in its game mode while the app asks for it.
/// Nothing can ask Steam not to dim there: it counts the seconds since the last
/// input its compositor saw, so this makes one from time to time. Elsewhere
/// SDL's screen saver switch is enough by itself. Main thread only.
class GameModeAwake final {
 public:
  /// Null outside of game mode.
  static std::unique_ptr<GameModeAwake> ofThisSession();
  ~GameModeAwake();

  GameModeAwake(const GameModeAwake &) = delete;
  GameModeAwake &operator=(const GameModeAwake &) = delete;

 private:
  explicit GameModeAwake(std::string socket);

  void check();
  void run();

  const std::string socket_;
  MainLoop::Id timer_{0};
  std::mutex mutex_;
  std::condition_variable changed_;
  bool due_{false};
  bool closing_{false};
  std::jthread thread_;
};

} // namespace rnwebos
