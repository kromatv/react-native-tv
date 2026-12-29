#include "IdleCursor.h"

#include <SDL3/SDL_mouse.h>

#include <utility>

namespace rnwebos {

IdleCursor::IdleCursor(Hidden hidden, std::chrono::milliseconds shownFor)
    : hidden_(std::move(hidden)), shownFor_(shownFor) {
  hide();
}

IdleCursor::~IdleCursor() {
  if (timer_ != 0) MainLoop::get().removeTimer(timer_);
}

void IdleCursor::handleEvent(const SDL_Event &event) {
  if (event.type == SDL_EVENT_MOUSE_MOTION && (event.motion.xrel != 0 || event.motion.yrel != 0)) show();
  if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) hide();
}

void IdleCursor::show() {
  if (timer_ != 0) MainLoop::get().removeTimer(timer_);
  timer_ = MainLoop::get().addTimer(shownFor_, [this] {
    timer_ = 0;
    hide();
  });
  SDL_ShowCursor();
}

void IdleCursor::hide() {
  if (timer_ != 0) MainLoop::get().removeTimer(std::exchange(timer_, 0));
  if (SDL_CursorVisible()) hidden_();
  SDL_HideCursor();
}

} // namespace rnwebos
