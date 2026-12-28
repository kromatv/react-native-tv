#pragma once

#include <react/renderer/attributedstring/AttributedString.h>
#include <react/renderer/textlayoutmanager/TextMeasureCache.h>

#include <Evas.h>

#include <optional>

namespace rntizen {

/// The paragraph a textblock was filled with.
struct ParagraphText {
  const facebook::react::AttributedString &attributedString;
  /// 0 for every line.
  int maxLines{0};
  /// `TextblockContent::tightLineShift`.
  std::optional<int> tightLineShift;
};

/// The lines of `text` as `textblock` laid them out at `scale` device pixels
/// per point, in points, as `onTextLayout` reports them. A line's `ascender` is
/// how far its baseline is under its own top, so the first line's is the
/// paragraph's baseline, which Yoga aligns on. `capHeight` and `xHeight` are 0:
/// Evas gives neither. Main thread only.
facebook::react::LinesMeasurements
paragraphLines(Evas_Object *textblock, const ParagraphText &text, facebook::react::Float scale);

} // namespace rntizen
