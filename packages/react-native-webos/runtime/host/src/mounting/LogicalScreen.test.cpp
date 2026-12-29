#include "LogicalScreen.h"

#include <doctest/doctest.h>

namespace rnwebos {

TEST_CASE("pointScaleFactor is the largest scale at which the logical screen fits the window") {
  CHECK(pointScaleFactor({.width = 1280, .height = 720}) == doctest::Approx(2.0 / 3.0));
  CHECK(pointScaleFactor({.width = 1920, .height = 1080}) == 1);
  CHECK(pointScaleFactor({.width = 3840, .height = 2160}) == 2);
  CHECK(pointScaleFactor({.width = 1920, .height = 1200}) == 1);
  CHECK(pointScaleFactor({.width = 2560, .height = 1080}) == 1);
}

TEST_CASE("pointScaleFactor is one pixel per point in a window with no area") {
  CHECK(pointScaleFactor({.width = 0, .height = 0}) == 1);
  CHECK(pointScaleFactor({.width = 1920, .height = 0}) == 1);
  CHECK(pointScaleFactor({.width = -1, .height = 1080}) == 1);
}

TEST_CASE("the logical screen keeps the shape of the window") {
  CHECK(logicalScreenSize({.width = 1280, .height = 800}) == facebook::react::Size{.width = 1920, .height = 1200});
  CHECK(logicalScreenSize({.width = 0, .height = 800}) == kDesignScreenSize);
  CHECK(logicalScreenSize({.width = 1280, .height = 0}) == kDesignScreenSize);
}

TEST_CASE("the logical screen follows the window the app is in") {
  setCurrentLogicalScreen({.width = 1280, .height = 800});
  CHECK(currentLogicalScreen() == facebook::react::Size{.width = 1920, .height = 1200});

  setCurrentLogicalScreen(kDesignScreenSize);
  CHECK(currentLogicalScreen() == kDesignScreenSize);
}

} // namespace rnwebos
