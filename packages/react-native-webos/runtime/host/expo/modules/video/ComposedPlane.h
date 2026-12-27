#pragma once

#include "VideoPlane.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkRect.h"

namespace rnwebos::expo {

/// A video plane where the device has none: its picture is composited under
/// everything the scene drew, as a TV composites its plane under the app's
/// graphics, so it shows only where the app left its pixels transparent.
/// Main thread only.
class ComposedPlane : public VideoPlane, private SceneLayer {
 public:
  ~ComposedPlane() override;

  std::string windowId() override;
  void show(Scene &scene, const PixelRect &source, const PixelRect &destination) override;
  void hide() override;

 protected:
  /// Fills `target`, in window pixels, with the part `source` of the frame, in
  /// frame pixels; an empty `source` is the whole frame. Everything it draws is
  /// blended with `SkBlendMode::kDstOver`, which leaves the app's pixels on top.
  virtual void paint(SkCanvas &canvas, const PixelRect &source, const SkRect &target) = 0;
  /// The view changed size.
  virtual void resized() {
    // Only a plane that keeps its picture at the view's size has to follow.
  }

  /// The picture changed: the scene is drawn again when it shows it.
  void invalidate();
  /// The scene's size over the 1080 lines a TV's window has.
  float sceneScale() const;

 private:
  void draw(SkCanvas &canvas) override;

  Scene *scene_{nullptr};
  PixelRect source_;
  PixelRect destination_;
};

} // namespace rnwebos::expo
