#pragma once

#include "../views/PixelGeometry.h"

#include "include/core/SkCanvas.h"

namespace rnwebos {

/// The buttons a floating picture shows while the pointer is on it.
enum class PictureButton { None, Toggle, Close, Expand };

/// What the controls of a floating picture say of its film.
struct PictureFilm {
  bool playing{false};
  /// How much of it has played, from 0 to 1.
  double progress{0};
};

/// The button under `point` in a picture of `size`, where `scale` pixels make a point.
PictureButton pictureButtonAt(PixelSize size, float scale, PixelPoint point);

/// Draws the buttons over a picture of `size`, `pointed` brighter than the others, and the progress of `film`.
void drawPictureControls(SkCanvas &canvas, PixelSize size, float scale, const PictureFilm &film, PictureButton pointed);

} // namespace rnwebos
