#include "WheelScroll.h"

#include <doctest/doctest.h>

namespace rnwebos {

namespace {

using std::chrono::milliseconds;

struct Fingers {
  WheelScroll scroll;
  WheelScroll::Clock::time_point now{std::chrono::hours(1)};

  SkVector move(float x, float y, milliseconds later = milliseconds(16)) {
    now += later;
    return scroll.follow({x, y}, now);
  }
};

} // namespace

TEST_CASE_FIXTURE(Fingers, "fingers that go down a little askew scroll down only") {
  CHECK(move(1, 12) == SkVector{0, 12});
  CHECK(move(3, 20) == SkVector{0, 20});
  CHECK(move(4, 2) == SkVector{0, 2});
}

TEST_CASE_FIXTURE(Fingers, "fingers that turn scroll along the other axis, on a view to find again") {
  move(0, 10);
  scroll.hold(7);
  CHECK(move(2, 9) == SkVector{0, 9});
  CHECK(scroll.view() == 7);

  move(30, 1);

  CHECK(move(30, 1) == SkVector{30, 0});
  CHECK(scroll.view() == 0);
}

TEST_CASE_FIXTURE(Fingers, "a scroll keeps its view until the fingers rest") {
  move(0, 10);
  scroll.hold(7);
  move(0, 10, milliseconds(150));
  CHECK(scroll.view() == 7);

  CHECK(move(5, 4, milliseconds(300)) == SkVector{5, 0});
  CHECK(scroll.view() == 0);
}

} // namespace rnwebos
