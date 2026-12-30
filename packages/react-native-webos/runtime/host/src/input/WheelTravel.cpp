#include "WheelTravel.h"

#include <SDL3/SDL_keyboard.h>

namespace rnwebos {

namespace {

// A browser scrolls about this far for one notch of a wheel.
constexpr float kNotch = 100;

} // namespace

void listenToWheels() {
  // SDL counts every wheel in notches here.
}

WheelTravel travelOf(const SDL_MouseWheelEvent &wheel) {
  const SkVector distance{wheel.x * kNotch, -wheel.y * kNotch};
  const bool turnsSideways = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0 && wheel.x == 0;
  return {.distance = turnsSideways ? SkVector{distance.y(), 0} : distance};
}

} // namespace rnwebos
