#pragma once

#include "ComposedPlane.h"

#include "include/core/SkImage.h"
#include "include/core/SkRefCnt.h"

namespace rnwebos::expo {

/// The plane of a player that decodes: its last frame, black before the first.
/// Main thread only.
class MpvPlane final : public ComposedPlane {
 public:
  /// Shows `picture`, a frame of the stream whose own size is `frame`; the
  /// picture may be smaller. Null empties the plane.
  void setFrame(PixelSize frame, sk_sp<SkImage> picture);
  bool sendPictures(PictureHandler handler) override;

 private:
  void paint(SkCanvas &canvas, const PixelRect &source, const SkRect &target) override;

  PixelSize frame_;
  sk_sp<SkImage> picture_;
  PictureHandler handler_;
};

} // namespace rnwebos::expo
