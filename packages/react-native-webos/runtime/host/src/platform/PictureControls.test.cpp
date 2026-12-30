#include "PictureControls.h"

#include "../render/RasterTarget.test.h"

#include <doctest/doctest.h>

namespace rnwebos {

namespace {

constexpr PixelSize kSize{.width = 480, .height = 270};

SkColor drawnAt(const PictureFilm &film, PixelPoint point) {
  const testing::RasterTarget target(kSize);
  target.canvas().clear(SK_ColorBLUE);
  drawPictureControls(target.canvas(), kSize, 1, film, PictureButton::None);
  return target.at(point.x, point.y);
}

} // namespace

TEST_CASE("a floating picture has its buttons in the middle and in both upper corners") {
  CHECK(pictureButtonAt(kSize, 1, {.x = 240, .y = 135}) == PictureButton::Toggle);
  CHECK(pictureButtonAt(kSize, 1, {.x = 26, .y = 26}) == PictureButton::Close);
  CHECK(pictureButtonAt(kSize, 1, {.x = 454, .y = 26}) == PictureButton::Expand);
  CHECK(pictureButtonAt(kSize, 1, {.x = 240, .y = 220}) == PictureButton::None);
}

TEST_CASE("the buttons are twice as large on a screen with twice the pixels") {
  CHECK(pictureButtonAt({.width = 960, .height = 540}, 2, {.x = 80, .y = 60}) == PictureButton::Close);
  CHECK(pictureButtonAt({.width = 960, .height = 540}, 1, {.x = 80, .y = 60}) == PictureButton::None);
}

TEST_CASE("the button in the middle shows what pressing it does") {
  constexpr PixelPoint betweenTheBars{.x = 240, .y = 135};

  CHECK(drawnAt({.playing = false}, betweenTheBars) == SK_ColorWHITE);
  CHECK(drawnAt({.playing = true}, betweenTheBars) != SK_ColorWHITE);
}

TEST_CASE("the line under the picture is as long as what has played of the film") {
  CHECK(drawnAt({.progress = 0.5}, {.x = 200, .y = 268}) == SK_ColorWHITE);
  CHECK(drawnAt({.progress = 0.5}, {.x = 280, .y = 268}) != SK_ColorWHITE);
}

} // namespace rnwebos
