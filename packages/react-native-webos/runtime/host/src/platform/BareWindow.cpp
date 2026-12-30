#include "BareWindow.h"

#include "include/core/SkRRect.h"

namespace rnwebos {

namespace {

constexpr float kRadius = 12;

} // namespace

SDL_WindowFlags bareWindowFlags() {
  return SDL_WINDOW_BORDERLESS | SDL_WINDOW_TRANSPARENT;
}

void dressBareWindow(SDL_Window * /*window*/) {
  // A desktop draws such a window as it is.
}

void cutCorners(SkCanvas &canvas, PixelSize size, float scale) {
  const auto window = SkRect::MakeIWH(size.width, size.height);
  canvas.save();
  canvas.clipRRect(SkRRect::MakeRectXY(window, kRadius * scale, kRadius * scale), SkClipOp::kDifference, true);
  canvas.clear(SK_ColorTRANSPARENT);
  canvas.restore();
}

} // namespace rnwebos
