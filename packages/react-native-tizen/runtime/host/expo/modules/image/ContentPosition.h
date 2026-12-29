#pragma once

#include <folly/dynamic.h>

namespace rntizen::expo {

/// Where a picture stands on one axis of its view.
struct EdgeDistance {
  /// The share of the room the picture leaves, 0.5 in the middle.
  double share{0.5};
  /// Points added to it.
  double points{0};
  /// Counted from the right or the bottom edge.
  bool fromEnd{false};

  /// The distance from the left or the top edge, in pixels, of a picture that
  /// leaves `room` pixels free, or overflows by them when negative.
  double offset(double room, double pointScale) const;

  bool operator==(const EdgeDistance &) const = default;
};

/// expo-image's `contentPosition`: one horizontal and one vertical distance,
/// each a number of points or a percentage string.
struct ContentPosition {
  EdgeDistance x;
  EdgeDistance y;

  bool operator==(const ContentPosition &) const = default;
};

/// Reads the object expo-image sends. An edge it does not name, or that it
/// cannot read, is centered.
ContentPosition contentPositionFrom(const folly::dynamic &value);

} // namespace rntizen::expo
