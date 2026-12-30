#include "PictureControls.h"

#include "include/core/SkPaint.h"
#include "include/core/SkPath.h"
#include "include/core/SkPathBuilder.h"
#include "include/core/SkRRect.h"

#include <algorithm>
#include <array>

namespace rnwebos {

namespace {

constexpr float kCornerRadius = 16;
constexpr float kMiddleRadius = 26;
constexpr float kInset = 10;
constexpr float kLine = 2;
constexpr float kProgressHeight = 3;
constexpr SkColor kShade = SkColorSetARGB(0x66, 0, 0, 0);
constexpr SkColor kButton = SkColorSetARGB(0x8C, 0, 0, 0);
constexpr SkColor kPointedButton = SkColorSetARGB(0xD9, 0x33, 0x33, 0x33);
constexpr SkColor kTrack = SkColorSetARGB(0x59, 0xFF, 0xFF, 0xFF);

struct Disc {
  PictureButton button;
  SkPoint center;
  float radius;
};

std::array<Disc, 3> discsOf(PixelSize size, float scale) {
  using enum PictureButton;
  const auto width = static_cast<float>(size.width);
  const auto height = static_cast<float>(size.height);
  const float inset = (kInset + kCornerRadius) * scale;
  return {
      Disc{.button = Toggle, .center = {width / 2, height / 2}, .radius = kMiddleRadius * scale},
      Disc{.button = Close, .center = {inset, inset}, .radius = kCornerRadius * scale},
      Disc{.button = Expand, .center = {width - inset, inset}, .radius = kCornerRadius * scale}};
}

SkPaint fill(SkColor color) {
  SkPaint paint;
  paint.setAntiAlias(true);
  paint.setColor(color);
  return paint;
}

SkPaint line(float scale) {
  SkPaint paint = fill(SK_ColorWHITE);
  paint.setStyle(SkPaint::kStroke_Style);
  paint.setStrokeWidth(kLine * scale);
  paint.setStrokeCap(SkPaint::kRound_Cap);
  paint.setStrokeJoin(SkPaint::kRound_Join);
  return paint;
}

void drawPause(SkCanvas &canvas, float unit) {
  const auto paint = fill(SK_ColorWHITE);
  for (const float x : {-7.0F, 2.0F}) {
    canvas.drawRRect(SkRRect::MakeRectXY(SkRect::MakeXYWH(x * unit, -9 * unit, 5 * unit, 18 * unit), unit, unit), paint);
  }
}

void drawPlay(SkCanvas &canvas, float unit) {
  SkPathBuilder path;
  path.moveTo(-6 * unit, -10 * unit);
  path.lineTo(11 * unit, 0);
  path.lineTo(-6 * unit, 10 * unit);
  path.close();
  canvas.drawPath(path.detach(), fill(SK_ColorWHITE));
}

void drawClose(SkCanvas &canvas, float unit) {
  const auto paint = line(unit);
  const float arm = 5 * unit;
  canvas.drawLine(-arm, -arm, arm, arm, paint);
  canvas.drawLine(-arm, arm, arm, -arm, paint);
}

/// Two arrows that part, for the film to fill the app again.
void drawExpand(SkCanvas &canvas, float unit) {
  const auto paint = line(unit);
  for (const float way : {1.0F, -1.0F}) {
    const float tip = 6 * unit * way;
    const float back = 1.5F * unit * way;
    canvas.drawLine(back, -back, tip, -tip, paint);
    canvas.drawLine(back, -tip, tip, -tip, paint);
    canvas.drawLine(tip, -back, tip, -tip, paint);
  }
}

void drawFace(SkCanvas &canvas, PictureButton button, float scale, bool playing) {
  using enum PictureButton;
  if (button == Close) return drawClose(canvas, scale);
  if (button == Expand) return drawExpand(canvas, scale);
  if (playing) return drawPause(canvas, scale);
  drawPlay(canvas, scale);
}

void drawProgress(SkCanvas &canvas, PixelSize size, float scale, double progress) {
  const auto width = static_cast<float>(size.width);
  const float top = static_cast<float>(size.height) - kProgressHeight * scale;
  canvas.drawRect(SkRect::MakeLTRB(0, top, width, static_cast<float>(size.height)), fill(kTrack));
  const auto played = static_cast<float>(std::clamp(progress, 0.0, 1.0)) * width;
  canvas.drawRect(SkRect::MakeLTRB(0, top, played, static_cast<float>(size.height)), fill(SK_ColorWHITE));
}

} // namespace

PictureButton pictureButtonAt(PixelSize size, float scale, PixelPoint point) {
  const SkPoint at{static_cast<float>(point.x), static_cast<float>(point.y)};
  for (const auto &disc : discsOf(size, scale)) {
    if (SkPoint::Distance(disc.center, at) <= disc.radius + kInset / 2 * scale) return disc.button;
  }
  return PictureButton::None;
}

void drawPictureControls(SkCanvas &canvas, PixelSize size, float scale, const PictureFilm &film, PictureButton pointed) {
  canvas.drawColor(kShade);
  for (const auto &disc : discsOf(size, scale)) {
    const SkAutoCanvasRestore restore(&canvas, true);
    canvas.translate(disc.center.x(), disc.center.y());
    canvas.drawCircle(0, 0, disc.radius, fill(disc.button == pointed ? kPointedButton : kButton));
    drawFace(canvas, disc.button, scale, film.playing);
  }
  drawProgress(canvas, size, scale, film.progress);
}

} // namespace rnwebos
