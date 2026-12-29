#include "ContentPosition.h"

#include <doctest/doctest.h>

namespace rnwebos::expo {

using folly::dynamic;

TEST_CASE("a picture stands in the middle of its view until it is told where") {
  CHECK(contentPositionFrom(nullptr) == ImagePosition{});
  CHECK(contentPositionFrom(dynamic::object("top", "50%")("left", "50%")) == ImagePosition{});
  CHECK(contentPositionFrom(dynamic::object("top", "center")("left", "wide%")) == ImagePosition{});
  CHECK(contentPositionFrom(dynamic::object("top", nullptr)) == ImagePosition{});
  CHECK(ImagePosition{}.x.offset(300, 2) == doctest::Approx(150));
}

TEST_CASE("a percentage is a share of the room the picture leaves") {
  const auto position = contentPositionFrom(dynamic::object("left", "0%")("top", "100%"));

  CHECK(position.x.offset(300, 2) == doctest::Approx(0));
  CHECK(position.y.offset(80, 2) == doctest::Approx(80));
}

TEST_CASE("a percentage keeps the same point of a picture larger than its view in sight") {
  const auto position = contentPositionFrom(dynamic::object("left", "50%")("top", "18%"));

  CHECK(position.y.offset(-500, 1) == doctest::Approx(-90));
}

TEST_CASE("a number is a distance in points from the edge it names") {
  const auto position = contentPositionFrom(dynamic::object("right", 10)("bottom", 0));

  CHECK(position.x.offset(300, 2) == doctest::Approx(280));
  CHECK(position.y.offset(80, 2) == doctest::Approx(80));
}

} // namespace rnwebos::expo
