#include "PicturePlace.h"

#include <doctest/doctest.h>

namespace rnwebos {

namespace {

constexpr PixelRect kScreen{.x = 100, .y = 40, .width = 1920, .height = 1040};
constexpr PixelRect kPlace{.x = 1000, .y = 600, .width = 480, .height = 270};

} // namespace

TEST_CASE("a floating picture opens in the lower right corner, a quarter of the screen wide") {
  CHECK(pictureCornerOf(kScreen, {.width = 1920, .height = 1080}, 20) ==
        PixelRect{.x = 1520, .y = 790, .width = 480, .height = 270});
}

TEST_CASE("an upright film opens as high as a wide one is wide") {
  CHECK(pictureCornerOf(kScreen, {.width = 1080, .height = 1920}, 20) ==
        PixelRect{.x = 1730, .y = 580, .width = 270, .height = 480});
}

TEST_CASE("a corner of the picture resizes it, and the rest of it moves it") {
  constexpr PixelSize size{.width = 480, .height = 270};

  CHECK(pictureGripAt(size, {.x = 3, .y = 3}, 16) == PictureGrip::TopLeft);
  CHECK(pictureGripAt(size, {.x = 477, .y = 3}, 16) == PictureGrip::TopRight);
  CHECK(pictureGripAt(size, {.x = 3, .y = 268}, 16) == PictureGrip::BottomLeft);
  CHECK(pictureGripAt(size, {.x = 477, .y = 268}, 16) == PictureGrip::BottomRight);
  CHECK(pictureGripAt(size, {.x = 240, .y = 3}, 16) == PictureGrip::Whole);
  CHECK(pictureGripAt(size, {.x = 3, .y = 100}, 16) == PictureGrip::Whole);
}

TEST_CASE("a picture held by its middle follows the pointer") {
  CHECK(draggedPicture(kPlace, PictureGrip::Whole, {.x = -30, .y = 12}, kScreen) ==
        PixelRect{.x = 970, .y = 612, .width = 480, .height = 270});
}

TEST_CASE("a corner that is dragged leaves the opposite one where it is, and the picture its shape") {
  CHECK(draggedPicture(kPlace, PictureGrip::BottomRight, {.x = 160, .y = 0}, kScreen) ==
        PixelRect{.x = 1000, .y = 600, .width = 640, .height = 360});
  CHECK(draggedPicture(kPlace, PictureGrip::TopLeft, {.x = -160, .y = 0}, kScreen) ==
        PixelRect{.x = 840, .y = 510, .width = 640, .height = 360});
  CHECK(draggedPicture(kPlace, PictureGrip::TopRight, {.x = -160, .y = 0}, kScreen) ==
        PixelRect{.x = 1000, .y = 690, .width = 320, .height = 180});
  CHECK(draggedPicture(kPlace, PictureGrip::BottomLeft, {.x = 160, .y = 0}, kScreen) ==
        PixelRect{.x = 1160, .y = 600, .width = 320, .height = 180});
}

TEST_CASE("a picture gets no smaller than a tenth of the screen, and no larger than the screen") {
  CHECK(draggedPicture(kPlace, PictureGrip::BottomRight, {.x = -470, .y = 0}, kScreen).width == 192);
  CHECK(draggedPicture(kPlace, PictureGrip::BottomRight, {.x = 5000, .y = 0}, kScreen) ==
        PixelRect{.x = 1000, .y = 600, .width = 1849, .height = 1040});
}

} // namespace rnwebos
