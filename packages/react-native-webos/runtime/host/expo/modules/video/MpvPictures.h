#pragma once

#include "views/PixelGeometry.h"

namespace rnwebos::expo {

/// Where the pictures of one mpv player are drawn. Main thread only.
class MpvPictures {
 public:
  virtual ~MpvPictures() = default;

  /// The size of the pictures, and draws the current one again. Nothing is
  /// drawn at an empty size, which is the first one and forgets that picture.
  virtual void setSize(PixelSize size) = 0;
};

} // namespace rnwebos::expo
