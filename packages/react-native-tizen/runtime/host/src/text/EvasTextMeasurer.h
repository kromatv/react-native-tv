#pragma once

#include "UnwrappedSizes.h"

#include <react/renderer/textlayoutmanager/TextMeasurer.h>

#include <Ecore_Evas.h>

namespace rntizen {

/// Measures paragraphs with an Evas textblock on an offscreen canvas, the same
/// engine ParagraphView draws with. Evas is single-threaded and its font caches
/// are shared by every canvas (efl-rendering.md section 7), so a measurement
/// from Fabric's layout thread runs on the main loop, ahead of queued work and
/// between the mutations of a mount (`runOnMainThreadSoon`). A paragraph that
/// fits unwrapped is measured once for every width it fits. Shadows are left
/// out, as on every platform: ParagraphView makes room for them around the box
/// (`textblockRoom`). `pointScale` is the surface's device pixels per point, for
/// the one measurement React Native gives no scale for. Create and destroy it
/// on the main thread.
class EvasTextMeasurer final : public facebook::react::TextMeasurer {
 public:
  explicit EvasTextMeasurer(facebook::react::Float pointScale = 1);
  ~EvasTextMeasurer() override;

  EvasTextMeasurer(const EvasTextMeasurer &) = delete;
  EvasTextMeasurer &operator=(const EvasTextMeasurer &) = delete;

  facebook::react::Size measure(
      const facebook::react::AttributedString &attributedString,
      const facebook::react::ParagraphAttributes &paragraphAttributes,
      facebook::react::Size maximumSize,
      facebook::react::Float pointScaleFactor) const override;

  facebook::react::LinesMeasurements measureLines(
      const facebook::react::AttributedString &attributedString,
      const facebook::react::ParagraphAttributes &paragraphAttributes,
      facebook::react::Size size) const override;

 private:
  const facebook::react::Float pointScale_;
  Ecore_Evas *canvas_;
  Evas_Object *textblock_;
  Evas_Textblock_Style *style_;
  UnwrappedSizes unwrapped_;
};

} // namespace rntizen
