#include "WheelTravel.h"

#include <SDL3/SDL_keyboard.h>

#include <doctest/doctest.h>

namespace rnwebos {

namespace {

SDL_MouseWheelEvent turned(float x, float y) {
  SDL_MouseWheelEvent wheel{};
  wheel.x = x;
  wheel.y = y;
  return wheel;
}

} // namespace

TEST_CASE("a notch towards the user goes 100 points down, and one to the right 100 to the right") {
  CHECK(travelOf(turned(0, -1)).distance == SkVector{0, 100});
  CHECK(travelOf(turned(1, 0)).distance == SkVector{100, 0});
  CHECK(travelOf(turned(1, 0)).unit == WheelTravel::Unit::Points);
}

TEST_CASE("only whole notches are far enough apart to glide between") {
  CHECK(travelOf(turned(0, -1)).isNotched);
  CHECK(travelOf(turned(0, 3)).isNotched);
  CHECK_FALSE(travelOf(turned(0, -0.1F)).isNotched);
  CHECK_FALSE(travelOf(turned(0.5F, 0)).isNotched);
}

TEST_CASE("Shift turns the wheel sideways, and leaves alone one that already goes there") {
  SDL_SetModState(SDL_KMOD_LSHIFT);
  CHECK(travelOf(turned(0, -1)).distance == SkVector{100, 0});
  CHECK(travelOf(turned(-1, 0)).distance == SkVector{-100, 0});
  SDL_SetModState(SDL_KMOD_NONE);
}

} // namespace rnwebos
