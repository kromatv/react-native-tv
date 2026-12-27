#include "KeyboardEvents.h"

#include "../mounting/LogicalScreen.h"

#include <react/renderer/graphics/Rect.h>

#include <optional>
#include <utility>

namespace rntizen {

namespace {

using facebook::react::Rect;

constexpr Rect kNothingCovered{
    .origin = {.x = 0, .y = kLogicalScreenSize.height},
    .size = {.width = kLogicalScreenSize.width, .height = 0}};

bool hasPlace(const std::optional<PixelRect> &panel) {
  return panel && panel->width > 0 && panel->height > 0;
}

Rect coveredPoints(const std::optional<PixelRect> &panel, facebook::react::Float scale) {
  if (!hasPlace(panel)) return kNothingCovered;
  return {
      .origin = {.x = panel->x / scale, .y = panel->y / scale},
      .size = {.width = panel->width / scale, .height = panel->height / scale}};
}

folly::dynamic payloadFor(const Rect &covered) {
  return folly::dynamic::object("duration", 0)("easing", "keyboard")(
      "endCoordinates",
      folly::dynamic::object("screenX", covered.origin.x)("screenY", covered.origin.y)("width", covered.size.width)(
          "height", covered.size.height));
}

} // namespace

ImePanelListener keyboardEvents(
    facebook::react::Size windowSize,
    std::function<void(const std::string &eventName, folly::dynamic payload)> emit) {
  return [scale = pointScaleFactor(windowSize), emit = std::move(emit), last = std::optional<PixelRect>()](
             const std::optional<PixelRect> &panel) mutable {
    const bool isLosingItsPlace = panel && last && !hasPlace(panel);
    if (panel == last || isLosingItsPlace) return;
    last = panel;
    emit(panel ? "keyboardDidShow" : "keyboardDidHide", payloadFor(coveredPoints(panel, scale)));
  };
}

} // namespace rntizen
