#include "EvasTextMeasurer.h"

#include <doctest/doctest.h>

#include <Ecore_Evas.h>

#include <limits>
#include <string>

namespace rntizen {

namespace {

using facebook::react::AttributedString;
using facebook::react::Float;
using facebook::react::ParagraphAttributes;
using facebook::react::Size;

void initializeCanvases() {
  static const bool initialized = ecore_evas_init() > 0;
  REQUIRE(initialized);
}

AttributedString paragraph(const std::string &text, Float lineHeight = std::numeric_limits<Float>::quiet_NaN()) {
  facebook::react::TextAttributes attributes{};
  attributes.fontSize = 20;
  attributes.lineHeight = lineHeight;
  AttributedString string;
  string.appendFragment({.string = text, .textAttributes = attributes, .parentShadowView = {}});
  return string;
}

} // namespace

TEST_CASE("EvasTextMeasurer measures a line once for every width it fits") {
  initializeCanvases();
  const EvasTextMeasurer measurer;
  const ParagraphAttributes attributes{};

  const auto first = measurer.measure(paragraph("Hello"), attributes, {.width = 1000, .height = 1000}, 1);
  const auto wider = measurer.measure(paragraph("Hello"), attributes, {.width = 1500, .height = 1000}, 1);

  CHECK(first.width > 0);
  CHECK(first.height > 0);
  CHECK(wider == first);
}

TEST_CASE("EvasTextMeasurer wraps a paragraph and cuts it after its lines") {
  initializeCanvases();
  const EvasTextMeasurer measurer;
  const auto text = paragraph("one two three four five six seven eight nine ten eleven twelve");
  ParagraphAttributes twoLines{};
  twoLines.maximumNumberOfLines = 2;

  const auto line = measurer.measure(paragraph("one"), {}, {.width = 1000, .height = 1000}, 1);
  const auto wrapped = measurer.measure(text, {}, {.width = 80, .height = 1000}, 1);
  const auto clamped = measurer.measure(text, twoLines, {.width = 80, .height = 1000}, 1);

  CHECK(wrapped.height > 2 * line.height);
  CHECK(clamped.height < wrapped.height);
}

TEST_CASE("EvasTextMeasurer measures a shadowed text as it does without its shadow") {
  initializeCanvases();
  auto shadowed = paragraph("11:05");
  auto &attributes = shadowed.getFragments().front().textAttributes;
  attributes.textShadowColor = facebook::react::colorFromRGBA(0, 0, 0, 255);
  attributes.textShadowOffset = Size{.width = 0, .height = 2};
  attributes.textShadowRadius = 8;

  const auto plain = EvasTextMeasurer().measure(paragraph("11:05"), {}, {.width = 1000, .height = 1000}, 1);
  const auto size = EvasTextMeasurer().measure(shadowed, {}, {.width = 1000, .height = 1000}, 1);

  CHECK(size == plain);
}

TEST_CASE("EvasTextMeasurer gives a paragraph a width its lines fit again") {
  initializeCanvases();
  const EvasTextMeasurer measurer;
  const auto text = paragraph("one two three   \nfour");

  const auto size = measurer.measure(text, {}, {.width = 1000, .height = 1000}, 1);
  const auto again = EvasTextMeasurer().measure(text, {}, {.width = size.width, .height = 1000}, 1);
  const auto wider = measurer.measure(text, {}, {.width = 1500, .height = 1000}, 1);

  CHECK(again == size);
  CHECK(wider == size);
}

TEST_CASE("EvasTextMeasurer measures a line height below the font's own") {
  initializeCanvases();
  const EvasTextMeasurer measurer;

  const auto natural = measurer.measure(paragraph("Hello"), {}, {.width = 1000, .height = 1000}, 1);
  const auto tight = measurer.measure(paragraph("Hello", 10), {}, {.width = 1000, .height = 1000}, 1);

  CHECK(tight.height > 0);
  CHECK(tight.height < natural.height);
}

} // namespace rntizen
