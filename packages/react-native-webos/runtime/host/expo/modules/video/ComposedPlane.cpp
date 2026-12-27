#include "ComposedPlane.h"

#include <utility>

namespace rnwebos::expo {

namespace {

constexpr int kPlaneOrder = Scene::kErrorOrder + 1000;
constexpr float kFullHeight = 1080;

} // namespace

// Not a call to `hide`, which a subclass may override.
ComposedPlane::~ComposedPlane() {
  if (scene_ != nullptr) scene_->removeLayer(*this);
}

std::string ComposedPlane::windowId() {
  return "_Window_Id_simulated";
}

void ComposedPlane::show(Scene &scene, const PixelRect &source, const PixelRect &destination) {
  if (scene_ != &scene) {
    hide();
    scene_ = &scene;
    scene.addLayer(*this, kPlaneOrder);
  }
  if (source == source_ && destination == destination_) return;
  const bool sameSize = destination.width == destination_.width && destination.height == destination_.height;
  source_ = source;
  destination_ = destination;
  if (!sameSize) resized();
  invalidate();
}

void ComposedPlane::hide() {
  if (scene_ == nullptr) return;
  std::exchange(scene_, nullptr)->removeLayer(*this);
  source_ = {};
  destination_ = {};
}

void ComposedPlane::invalidate() {
  if (scene_ != nullptr) scene_->invalidate();
}

float ComposedPlane::sceneScale() const {
  return scene_ != nullptr ? static_cast<float>(scene_->size().height) / kFullHeight : 1;
}

void ComposedPlane::draw(SkCanvas &canvas) {
  if (scene_ == nullptr || destination_.width <= 0 || destination_.height <= 0) return;
  const auto target = SkRect::MakeXYWH(
      static_cast<float>(destination_.x),
      static_cast<float>(destination_.y),
      static_cast<float>(destination_.width),
      static_cast<float>(destination_.height));
  paint(canvas, source_, target);
}

} // namespace rnwebos::expo
