#pragma once

#include "../views/PixelGeometry.h"

namespace rnwebos {

/// The part of a floating picture its owner holds: a corner resizes it, the rest moves it.
enum class PictureGrip { Whole, TopLeft, TopRight, BottomLeft, BottomRight };

/// The part of a window of `size` under `point`, whose corners are `corner` wide.
PictureGrip pictureGripAt(PixelSize size, PixelPoint point, int corner);

/// Where a floating picture as wide for its height as `picture` opens: in the
/// lower right corner of `screen`, `margin` away from its edges, a quarter of its width.
PixelRect pictureCornerOf(const PixelRect &screen, PixelSize picture, int margin);

/// `place` once its owner dragged `grip` by `by`. A corner keeps the shape of
/// the picture and the opposite corner, between a tenth of `screen` and the whole of it.
PixelRect draggedPicture(const PixelRect &place, PictureGrip grip, PixelPoint by, const PixelRect &screen);

} // namespace rnwebos
