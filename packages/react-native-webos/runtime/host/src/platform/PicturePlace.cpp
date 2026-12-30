#include "PicturePlace.h"

#include <algorithm>
#include <cmath>

namespace rnwebos {

namespace {

constexpr int kFirstShare = 4;
constexpr int kSmallestFirst = 320;
constexpr int kSmallestShare = 10;

int heightFor(int width, PixelSize picture) {
  return static_cast<int>(std::lround(static_cast<double>(width) * picture.height / picture.width));
}

int widthFor(int height, PixelSize picture) {
  return static_cast<int>(std::lround(static_cast<double>(height) * picture.width / picture.height));
}

int widestIn(const PixelRect &screen, PixelSize picture) {
  return std::min(screen.width, widthFor(screen.height, picture));
}

} // namespace

PictureGrip pictureGripAt(PixelSize size, PixelPoint point, int corner) {
  using enum PictureGrip;
  const bool isTop = point.y < corner;
  const bool isLeft = point.x < corner;
  if (!isTop && point.y < size.height - corner) return Whole;
  if (!isLeft && point.x < size.width - corner) return Whole;
  if (isTop) return isLeft ? TopLeft : TopRight;
  return isLeft ? BottomLeft : BottomRight;
}

PixelRect pictureCornerOf(const PixelRect &screen, PixelSize picture, int margin) {
  // A film held upright is as large to the eye as a wide one.
  const int side = std::max(screen.width / kFirstShare, kSmallestFirst);
  const int width = picture.width >= picture.height ? side : widthFor(side, picture);
  const int height = heightFor(width, picture);
  return {
      .x = screen.x + screen.width - width - margin,
      .y = screen.y + screen.height - height - margin,
      .width = width,
      .height = height};
}

PixelRect draggedPicture(const PixelRect &place, PictureGrip grip, PixelPoint by, const PixelRect &screen) {
  using enum PictureGrip;
  if (grip == Whole) return {.x = place.x + by.x, .y = place.y + by.y, .width = place.width, .height = place.height};
  const PixelSize shape{.width = place.width, .height = place.height};
  const bool holdsLeft = grip == TopLeft || grip == BottomLeft;
  const bool holdsTop = grip == TopLeft || grip == TopRight;
  const int widest = std::max(place.width, widestIn(screen, shape));
  const int narrowest = std::min(place.width, screen.width / kSmallestShare);
  const int width = std::clamp(place.width + (holdsLeft ? -by.x : by.x), narrowest, widest);
  const int height = heightFor(width, shape);
  return {
      .x = holdsLeft ? place.x + place.width - width : place.x,
      .y = holdsTop ? place.y + place.height - height : place.y,
      .width = width,
      .height = height};
}

} // namespace rnwebos
