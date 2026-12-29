#include "ContentPosition.h"

#include <folly/Conv.h>

#include <string_view>

namespace rntizen::expo {

namespace {

EdgeDistance distanceFrom(const folly::dynamic &value, bool fromEnd) {
  if (value.isNumber()) return {.share = 0, .points = value.asDouble(), .fromEnd = fromEnd};
  if (!value.isString()) return {};
  std::string_view text = value.getString();
  if (!text.ends_with('%')) return {};
  text.remove_suffix(1);
  const auto percent = folly::tryTo<double>(text);
  if (!percent) return {};
  return {.share = *percent / 100, .points = 0, .fromEnd = fromEnd};
}

EdgeDistance axisFrom(const folly::dynamic &value, const char *start, const char *end) {
  if (const auto *distance = value.get_ptr(start)) return distanceFrom(*distance, false);
  if (const auto *distance = value.get_ptr(end)) return distanceFrom(*distance, true);
  return {};
}

} // namespace

double EdgeDistance::offset(double room, double pointScale) const {
  const auto distance = room * share + points * pointScale;
  return fromEnd ? room - distance : distance;
}

ContentPosition contentPositionFrom(const folly::dynamic &value) {
  if (!value.isObject()) return {};
  return {.x = axisFrom(value, "left", "right"), .y = axisFrom(value, "top", "bottom")};
}

} // namespace rntizen::expo
