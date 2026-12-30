#include "WindowPlace.h"

#include <folly/Conv.h>
#include <folly/json.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>

namespace rnwebos {

namespace {

// A title bar this wide can be dragged back.
constexpr int kGrip = 80;

std::optional<int> numberIn(const folly::dynamic &json, const char *field) {
  const auto *value = json.get_ptr(field);
  return value != nullptr && value->isInt() ? std::optional(static_cast<int>(value->getInt())) : std::nullopt;
}

bool isSet(const folly::dynamic &json, const char *field) {
  const auto *value = json.get_ptr(field);
  return value != nullptr && value->isBool() && value->getBool();
}

std::optional<WindowPlace> placeIn(const folly::dynamic &json) {
  if (!json.isObject()) return std::nullopt;
  const auto x = numberIn(json, "x");
  const auto y = numberIn(json, "y");
  const auto width = numberIn(json, "width");
  const auto height = numberIn(json, "height");
  if (!x.has_value() || !y.has_value() || width.value_or(0) <= 0 || height.value_or(0) <= 0) return std::nullopt;
  return WindowPlace{
      .area = {.x = *x, .y = *y, .width = *width, .height = *height},
      .maximized = isSet(json, "maximized"),
      .fullscreen = isSet(json, "fullscreen"),
  };
}

int overlap(int start, int length, int otherStart, int otherLength) {
  return std::min(start + length, otherStart + otherLength) - std::max(start, otherStart);
}

} // namespace

std::optional<WindowPlace> readWindowPlace(const std::filesystem::path &file) {
  std::ifstream stream(file);
  const std::string text(std::istreambuf_iterator<char>(stream), {});
  if (text.empty()) return std::nullopt;
  try {
    return placeIn(folly::parseJson(text));
  } catch (const folly::json::parse_error &) {
    return std::nullopt;
  } catch (const folly::ConversionError &) {
    return std::nullopt;
  }
}

void writeWindowPlace(const std::filesystem::path &file, const WindowPlace &place) {
  const auto &area = place.area;
  std::ofstream(file) << folly::toJson(
      folly::dynamic::object("x", area.x)("y", area.y)("width", area.width)("height", area.height)(
          "maximized", place.maximized)("fullscreen", place.fullscreen));
}

PixelRect insideBorders(const PixelRect &screen, const WindowBorders &borders) {
  return {
      .x = screen.x + borders.left,
      .y = screen.y + borders.top,
      .width = screen.width - borders.left - borders.right,
      .height = screen.height - borders.top - borders.bottom,
  };
}

PixelRect centeredIn(const PixelRect &screen, PixelSize size) {
  const int width = std::min(size.width, screen.width);
  const int height = std::min(size.height, screen.height);
  return {
      .x = screen.x + (screen.width - width) / 2,
      .y = screen.y + (screen.height - height) / 2,
      .width = width,
      .height = height,
  };
}

bool isReachable(const PixelRect &area, const std::vector<PixelRect> &screens) {
  return std::ranges::any_of(screens, [&area](const PixelRect &screen) {
    return overlap(area.x, area.width, screen.x, screen.width) >= kGrip &&
           overlap(area.y, kGrip, screen.y, screen.height) >= kGrip / 2;
  });
}

} // namespace rnwebos
