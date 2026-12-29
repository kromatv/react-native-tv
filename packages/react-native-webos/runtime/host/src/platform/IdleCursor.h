#pragma once

#include "MainLoop.h"

#include <SDL3/SDL_events.h>

#include <functional>

namespace rnwebos {

/// Shows the mouse's cursor while it moves and hides it once it rests: an app
/// driven by a controller has none. Main thread only.
class IdleCursor final {
 public:
  using Hidden = std::function<void()>;

  explicit IdleCursor(Hidden hidden);
  ~IdleCursor();

  IdleCursor(const IdleCursor &) = delete;
  IdleCursor &operator=(const IdleCursor &) = delete;

  void handleEvent(const SDL_Event &event);

 private:
  void show();
  void hide();

  const Hidden hidden_;
  MainLoop::Id timer_{0};
};

} // namespace rnwebos
