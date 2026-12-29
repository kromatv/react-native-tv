#include "DragScroll.h"

#include "../threading/MainLoop.test.h"

#include <doctest/doctest.h>

#include <vector>

namespace rnwebos {

namespace {

using std::chrono::milliseconds;

struct Finger {
  const testing::MainLoopScope mainLoop;
  std::vector<SkVector> scrolled;
  DragScroll drag{[this](SkPoint, SkVector delta) {
    scrolled.push_back(delta);
    return hasRoom;
  }};
  bool hasRoom{true};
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

TEST_CASE_FIXTURE(Finger, "content let go of while it moves glides on, slower and slower, until it stands still") {
  start -= milliseconds(110);
  drag.begin({100, 400}, start);
  moveTo({100, 380}, 100);
  CHECK(drag.isScrolling());

  CHECK(drag.end(start + milliseconds(110)));
  CHECK(!drag.isScrolling());
  mainLoop.runFor(milliseconds(900));

  REQUIRE(scrolled.size() > 3);
  const auto glides = scrolled.size();
  CHECK(scrolled[1].y() > 0);
  mainLoop.runFor(milliseconds(100));
  CHECK(scrolled.size() == glides);
}

TEST_CASE_FIXTURE(Finger, "a glide ends where the content does") {
  drag.begin({100, 400}, start);
  moveTo({100, 300}, 16);
  hasRoom = false;

  drag.end(start + milliseconds(20));
  mainLoop.runFor(milliseconds(100));

  CHECK(scrolled.size() == 2);
}

TEST_CASE_FIXTURE(Finger, "a finger that rests before it lets go leaves the content where it is") {
  drag.begin({100, 400}, start);
  moveTo({100, 300}, 16);

  CHECK(drag.end(start + milliseconds(200)));
  mainLoop.runFor(milliseconds(50));

  CHECK(scrolled.size() == 1);
}

TEST_CASE_FIXTURE(Finger, "a finger put down again stops a glide") {
  drag.begin({100, 400}, start);
  moveTo({100, 300}, 16);
  drag.end(start + milliseconds(20));

  drag.begin({100, 400}, start + milliseconds(24));
  mainLoop.runFor(milliseconds(50));

  CHECK(scrolled.size() == 1);
}

} // namespace rnwebos
