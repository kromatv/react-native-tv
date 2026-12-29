#pragma once

namespace rnwebos {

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

/// Where a picture stands in its view: centered until it is told where.
struct ImagePosition {
  EdgeDistance x;
  EdgeDistance y;

  bool operator==(const ImagePosition &) const = default;
};

} // namespace rnwebos
