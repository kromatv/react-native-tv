#include "EvasTextMeasurer.h"

#include "../threading/MainThread.h"
#include "LineSpan.h"
#include "ParagraphLines.h"
#include "TextblockMarkup.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace rntizen {

namespace {

constexpr int kUnboundedWidth = 100000;

struct FormattedSize {
  Evas_Coord width{0};
  Evas_Coord height{0};

  bool operator==(const FormattedSize &) const = default;
};

struct Measurement {
  facebook::react::Size size;
  std::optional<Evas_Coord> unwrappedWidth;
};

int widthLimit(facebook::react::Float width) {
  if (std::isinf(width) || std::isnan(width) || width > kUnboundedWidth) return kUnboundedWidth;
  return std::max(1, static_cast<int>(std::floor(width)));
}

facebook::react::AttributedString withoutShadows(facebook::react::AttributedString string) {
  for (auto &fragment : string.getFragments()) fragment.textAttributes.textShadowColor = {};
  return string;
}

FormattedSize formattedSize(const Evas_Object *textblock) {
  FormattedSize size;
  evas_object_textblock_size_formatted_get(textblock, &size.width, &size.height);
  return size;
}

FormattedSize unwrappedSize(const Evas_Object *textblock) {
  FormattedSize size;
  evas_object_textblock_size_native_get(textblock, &size.width, &size.height);
  return size;
}

bool hasLine(const Evas_Object *textblock, int line) {
  return evas_object_textblock_line_number_geometry_get(textblock, line, nullptr, nullptr, nullptr, nullptr) == EINA_TRUE;
}

// Evas sizes a line by its ink and breaks it on its pen position, which a
// trailing space or the last glyph's bearing puts further right: in a box of
// the formatted width a line can break again (efl-rendering.md section 5).
Evas_Coord widthKeepingLines(Evas_Object *textblock, const FormattedSize &laidOut, Evas_Coord limit) {
  Evas_Coord step = 1;
  for (auto width = laidOut.width; width < limit; width += step, step *= 2) {
    evas_object_resize(textblock, width, 0);
    if (formattedSize(textblock) == laidOut) return width;
  }
  evas_object_resize(textblock, limit, 0);
  return limit;
}

Measurement layOut(
    Evas_Object *textblock,
    Evas_Textblock_Style *style,
    const TextblockContent &content,
    int lines,
    int widthPixels,
    facebook::react::Float scale) {
  evas_textblock_style_set(style, content.style.c_str());
  evas_object_textblock_text_markup_set(textblock, content.markup.c_str());
  evas_object_resize(textblock, widthPixels, 0);
  const auto laidOut = formattedSize(textblock);
  const bool unwrapped = laidOut == unwrappedSize(textblock);
  const bool isOneWholeLine = unwrapped && !hasLine(textblock, 1);
  const auto width = isOneWholeLine ? laidOut.width : widthKeepingLines(textblock, laidOut, widthPixels);
  auto height = laidOut.height;
  Measurement measurement{};
  if (unwrapped) measurement.unwrappedWidth = width;
  Evas_Coord lineY = 0;
  Evas_Coord lineHeight = 0;
  if (lines > 0 && hasLine(textblock, lines) &&
      evas_object_textblock_line_number_geometry_get(textblock, lines - 1, nullptr, &lineY, nullptr, &lineHeight)) {
    height = lineY + lineHeight;
  }
  if (content.tightLineShift.has_value()) {
    const auto span = lineSpan(textblock, lines);
    height = span.bottom - span.top;
  }
  measurement.size = {
      .width = static_cast<facebook::react::Float>(width) / scale,
      .height = static_cast<facebook::react::Float>(height) / scale,
  };
  return measurement;
}

} // namespace

EvasTextMeasurer::EvasTextMeasurer(facebook::react::Float pointScale)
    : pointScale_(pointScale),
      canvas_(ecore_evas_buffer_new(1, 1)),
      textblock_(evas_object_textblock_add(ecore_evas_get(canvas_))),
      style_(evas_textblock_style_new()) {
  evas_object_textblock_style_set(textblock_, style_);
}

EvasTextMeasurer::~EvasTextMeasurer() {
  evas_object_del(textblock_);
  evas_textblock_style_free(style_);
  ecore_evas_free(canvas_);
}

facebook::react::Size EvasTextMeasurer::measure(
    const facebook::react::AttributedString &attributedString,
    const facebook::react::ParagraphAttributes &paragraphAttributes,
    facebook::react::Size maximumSize,
    facebook::react::Float pointScaleFactor) const {
  const auto scale = pointScaleFactor > 0 ? pointScaleFactor : 1;
  const auto widthPixels = widthLimit(maximumSize.width * scale);
  const UnwrappedSizes::Key key{
      .attributedString = attributedString,
      .paragraphAttributes = paragraphAttributes,
      .layoutConstraints = {},
      .pointScaleFactor = scale,
  };
  if (const auto size = unwrapped_.find(key, widthPixels)) return *size;
  Measurement measured{};
  runOnMainThreadSoon([&] {
    const auto content = textblockContent(withoutShadows(attributedString), paragraphAttributes, scale);
    measured = layOut(textblock_, style_, content, paragraphAttributes.maximumNumberOfLines, widthPixels, scale);
  });
  if (measured.unwrappedWidth.has_value()) unwrapped_.remember(key, *measured.unwrappedWidth, measured.size);
  return measured.size;
}

facebook::react::LinesMeasurements EvasTextMeasurer::measureLines(
    const facebook::react::AttributedString &attributedString,
    const facebook::react::ParagraphAttributes &paragraphAttributes,
    facebook::react::Size size) const {
  facebook::react::LinesMeasurements lines;
  runOnMainThreadSoon([&] {
    const auto content = textblockContent(withoutShadows(attributedString), paragraphAttributes, pointScale_);
    evas_textblock_style_set(style_, content.style.c_str());
    evas_object_textblock_text_markup_set(textblock_, content.markup.c_str());
    evas_object_resize(textblock_, widthLimit(std::ceil(size.width * pointScale_)), 0);
    const ParagraphText text{
        .attributedString = attributedString,
        .maxLines = paragraphAttributes.maximumNumberOfLines,
        .tightLineShift = content.tightLineShift,
    };
    lines = paragraphLines(textblock_, text, pointScale_);
  });
  return lines;
}

} // namespace rntizen
