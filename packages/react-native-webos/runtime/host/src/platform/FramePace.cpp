#include "FramePace.h"

#include "../tv/MediaSessions.h"
#include "HostWindow.h"

#include <SDL3/SDL_video.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <utility>

namespace rnwebos {

namespace {

using Clock = MainLoop::Clock;

constexpr std::chrono::seconds kUntouchedAfter{2};
constexpr std::chrono::seconds kOutOfSight{1};
// A little over a 60th of a second, so that a display said to run at 59.94 Hz keeps its rate.
constexpr std::chrono::microseconds kAtRest{16'900};
// A stick left alone still trembles.
constexpr int kStickMoved = 8'000;

constexpr SDL_WindowFlags kNotShown = SDL_WINDOW_OCCLUDED | SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN;

// The window that has the keyboard is in sight, whatever a window manager says of it.
bool isWindowOutOfSight() {
  const auto *window = HostWindow::current();
  if (window == nullptr) return false;
  const auto flags = SDL_GetWindowFlags(window->sdlWindow());
  return (flags & kNotShown) != 0 && (flags & SDL_WINDOW_INPUT_FOCUS) == 0;
}

bool isWithin(std::uint32_t type, SDL_EventType first, SDL_EventType last) {
  return type >= first && type <= last;
}

bool isUse(const SDL_Event &event) {
  if (event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION) return std::abs(event.gaxis.value) > kStickMoved;
  return isWithin(event.type, SDL_EVENT_WINDOW_FIRST, SDL_EVENT_MOUSE_REMOVED) ||
      isWithin(event.type, SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_EVENT_GAMEPAD_BUTTON_UP) ||
      isWithin(event.type, SDL_EVENT_FINGER_DOWN, SDL_EVENT_FINGER_CANCELED);
}

bool isPlaying() {
  const auto session = currentMediaSession();
  return session != nullptr && session->isPlaying();
}

} // namespace

FramePace::FramePace() : FramePace(isWindowOutOfSight) {}

FramePace::FramePace(OutOfSight outOfSight) : outOfSight_(std::move(outOfSight)) {
  MainLoop::get().setPace([this](Clock::duration refresh) { return period(refresh, Clock::now()); });
}

FramePace::~FramePace() {
  MainLoop::get().setPace(nullptr);
}

void FramePace::handleEvent(const SDL_Event &event) {
  if (isUse(event)) touched_ = Clock::now();
}

Clock::duration FramePace::period(Clock::duration refresh, Clock::time_point now) const {
  if (now - touched_ < kUntouchedAfter || isPlaying()) return refresh;
  if (outOfSight_()) return std::max<Clock::duration>(refresh, kOutOfSight);
  return refresh * std::max<std::int64_t>(1, kAtRest / refresh);
}

} // namespace rnwebos
