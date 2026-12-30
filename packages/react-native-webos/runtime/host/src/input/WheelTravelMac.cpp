#include "WheelTravel.h"

#include <SDL3/SDL_video.h>

#include <AppKit/AppKit.h>

namespace rnwebos {

namespace {

// What WebKit and Chromium scroll for a line of a wheel, which macOS already speeds up.
constexpr float kLine = 40;
// SDL's share of a point that fingers move.
constexpr float kFingerShare = 0.1F;

bool followsFingers = false;

// SDL gives both the same numbers. It sends its event while the system's own is being handled.
bool SDLCALL tellApart(void * /*context*/, SDL_Event *event) {
  if (event->type != SDL_EVENT_MOUSE_WHEEL) return true;
  NSEvent *current = NSApp.currentEvent;
  followsFingers = current.type == NSEventTypeScrollWheel && current.hasPreciseScrollingDeltas;
  return true;
}

} // namespace

void listenToWheels() {
  SDL_AddEventWatch(tellApart, nullptr);
}

WheelTravel travelOf(const SDL_MouseWheelEvent &wheel) {
  if (!followsFingers) return {.distance = {wheel.x * kLine, -wheel.y * kLine}, .isNotched = true};
  const float pixels = SDL_GetWindowPixelDensity(SDL_GetWindowFromID(wheel.windowID)) / kFingerShare;
  return {.distance = {wheel.x * pixels, -wheel.y * pixels}, .unit = WheelTravel::Unit::Pixels};
}

} // namespace rnwebos
