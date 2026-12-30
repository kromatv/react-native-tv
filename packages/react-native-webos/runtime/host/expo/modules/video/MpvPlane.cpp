#include "MpvPlane.h"

#include "include/core/SkPaint.h"
#include "include/core/SkSamplingOptions.h"

#include <utility>

namespace rnwebos::expo {

namespace {

SkRect partOf(const SkImage &picture, PixelSize frame, const PixelRect &source) {
  if (source.width <= 0 || source.height <= 0 || frame.width <= 0 || frame.height <= 0) return SkRect::Make(picture.bounds());
  const auto x = static_cast<float>(picture.width()) / static_cast<float>(frame.width);
  const auto y = static_cast<float>(picture.height()) / static_cast<float>(frame.height);
  return SkRect::MakeXYWH(
      static_cast<float>(source.x) * x,
      static_cast<float>(source.y) * y,
      static_cast<float>(source.width) * x,
      static_cast<float>(source.height) * y);
}

} // namespace

void MpvPlane::setFrame(PixelSize frame, sk_sp<SkImage> picture) {
  if (picture == nullptr && picture_ == nullptr) return;
  frame_ = frame;
  picture_ = std::move(picture);
  if (handler_) return handler_(picture_);
  invalidate();
}

bool MpvPlane::sendPictures(PictureHandler handler) {
  handler_ = std::move(handler);
  if (handler_) handler_(picture_);
  invalidate();
  return true;
}

void MpvPlane::paint(SkCanvas &canvas, const PixelRect &source, const SkRect &target) {
  SkPaint under;
  under.setBlendMode(SkBlendMode::kDstOver);
  if (picture_ == nullptr || handler_) {
    canvas.drawRect(target, under);
    return;
  }
  canvas.drawImageRect(
      picture_,
      partOf(*picture_, frame_, source),
      target,
      SkSamplingOptions(SkFilterMode::kLinear),
      &under,
      SkCanvas::kFast_SrcRectConstraint);
}

} // namespace rnwebos::expo
