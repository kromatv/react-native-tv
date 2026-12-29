#include "DragScroll.h"

#include <doctest/doctest.h>

#include <vector>

namespace rnwebos {

namespace {

using std::chrono::milliseconds;

struct Finger {
  std::vector<SkVector> scrolled;
  DragScroll drag{[this](SkPoint, SkVector delta) {
    scrolled.push_back(delta);
    return true;
  }};
  DragScroll::Clock::time_point start{DragScroll::Clock::now()};

  bool moveTo(SkPoint point, int after) {
    return drag.move(point, start + milliseconds(after));
  }
};

} // namespace

TEST_CASE_FIXTURE(Finger, "a finger that hardly moves presses") {
  drag.begin({100, 100}, start);

  CHECK(!moveTo({104, 107}, 16));
  CHECK(!drag.end(start + milliseconds(32)));
  CHECK(scrolled.empty());
}

TEST_CASE_FIXTURE(Finger, "the content follows the finger along the axis it set out on") {
  drag.begin({100, 100}, start);

  CHECK(moveTo({100, 80}, 16));
  CHECK(moveTo({140, 70}, 32));

  REQUIRE(scrolled.size() == 2);
  CHECK(scrolled[0] == SkVector{0, 20});
  CHECK(scrolled[1] == SkVector{0, 10});
}

TEST_CASE_FIXTURE(Finger, "a finger that sets out sideways scrolls a row") {
  drag.begin({100, 100}, start);

  CHECK(moveTo({60, 95}, 16));

  REQUIRE(scrolled.size() == 1);
  CHECK(scrolled[0] == SkVector{40, 0});
}

TEST_CASE_FIXTURE(Finger, "a finger that is not down moves nothing") {
  CHECK(!moveTo({60, 95}, 16));

  drag.begin({100, 100}, start);
  drag.cancel();

  CHECK(!moveTo({60, 95}, 16));
  CHECK(scrolled.empty());
}

} // namespace rnwebos
