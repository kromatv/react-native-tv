#pragma once

#include "ComposedPlane.h"

#include "modules/skparagraph/include/Paragraph.h"

#include <memory>
#include <string>

namespace rnwebos::expo {

/// The plane of a player that decodes nothing: a dark test picture with the
/// player's state written on it. A screenshot tells where the video is, how
/// large, and whether the hole is there. Main thread only.
class SimulatedPlane final : public ComposedPlane {
 public:
  /// What the picture is: a frame of `frame` pixels, `caption` at its top
  /// left and `subtitle`, when not empty, at its bottom.
  void setPicture(PixelSize frame, std::string caption, std::string subtitle);

 private:
  void paint(SkCanvas &canvas, const PixelRect &source, const SkRect &target) override;
  void resized() override;
  void drawFrame(SkCanvas &canvas, const PixelRect &source, const SkRect &target) const;

  PixelSize frame_;
  std::string caption_;
  std::string subtitle_;
  std::unique_ptr<skia::textlayout::Paragraph> captionText_;
  std::unique_ptr<skia::textlayout::Paragraph> subtitleText_;
};

} // namespace rnwebos::expo
