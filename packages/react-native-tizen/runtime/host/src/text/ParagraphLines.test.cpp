#include "ParagraphLines.h"

#include "EvasTextMeasurer.h"

#include <doctest/doctest.h>

#include <Ecore_Evas.h>

#include <limits>
#include <string>

namespace rntizen {

namespace {

using facebook::react::AttributedString;
using facebook::react::Float;
using facebook::react::LinesMeasurements;
using facebook::react::ParagraphAttributes;
using facebook::react::TextTransform;

constexpr Float kWide = 1000;

void append(AttributedString &string, const std::string &text, Float fontSize = 20) {
  facebook::react::TextAttributes attributes{};
  attributes.fontSize = fontSize;
  string.appendFragment({.string = text, .textAttributes = attributes, .parentShadowView = {}});
}

AttributedString textOf(const std::string &text, Float fontSize = 20) {
  AttributedString string;
  append(string, text, fontSize);
  return string;
}

LinesMeasurements linesOf(
    const AttributedString &string,
    Float width = kWide,
    const ParagraphAttributes &attributes = {},
    Float scale = 1) {
  static const bool initialized = ecore_evas_init() > 0;
  REQUIRE(initialized);
  return EvasTextMeasurer(scale).measureLines(string, attributes, {.width = width, .height = 0});
}

} // namespace

TEST_CASE("paragraphLines gives one line its text, its box and a baseline inside it") {
  const auto lines = linesOf(textOf("Hello, world"));
  const auto size = EvasTextMeasurer().measure(textOf("Hello, world"), {}, {.width = kWide, .height = kWide}, 1);

  REQUIRE(lines.size() == 1);
  CHECK(lines[0].text == "Hello, world");
  CHECK(lines[0].frame.origin.y == 0);
  CHECK(lines[0].frame.size.width > 0);
  CHECK(lines[0].frame.size.height <= size.height);
  CHECK(lines[0].ascender > size.height / 2);
  CHECK(lines[0].descender > 0);
  CHECK(lines[0].ascender + lines[0].descender == lines[0].frame.size.height);
}

TEST_CASE("paragraphLines stacks wrapped lines, each with the words it holds") {
  const auto lines = linesOf(textOf("one two three four five six seven eight"), 120);

  REQUIRE(lines.size() >= 3);
  std::string joined;
  Float top = 0;
  for (const auto &line : lines) {
    CHECK(line.frame.origin.y == top);
    CHECK(line.frame.size.width <= 120);
    joined += (joined.empty() ? "" : " ") + line.text;
    top += line.frame.size.height;
  }
  CHECK(joined == "one two three four five six seven eight");
}

TEST_CASE("paragraphLines counts a line break, an empty line and the lines a paragraph may show") {
  ParagraphAttributes two{};
  two.maximumNumberOfLines = 2;

  const auto all = linesOf(textOf("one\n\nthree\n"));
  const auto clamped = linesOf(textOf("one\n\nthree"), kWide, two);

  REQUIRE(all.size() == 4);
  CHECK(all[0].text == "one");
  CHECK(all[1].text.empty());
  CHECK(all[2].text == "three");
  CHECK(all[3].text.empty());
  CHECK(all[3].ascender > 0);
  CHECK(clamped.size() == 2);
}

TEST_CASE("paragraphLines cuts a line at its characters, not its bytes, and in the case shown") {
  auto upper = textOf("élève");
  upper.getFragments().front().textAttributes.textTransform = TextTransform::Uppercase;

  const auto accents = linesOf(textOf("élève à l'école <b> 😀\nfin"));
  const auto shouted = linesOf(upper);

  REQUIRE(accents.size() == 2);
  CHECK(accents[0].text == "élève à l'école <b> 😀");
  CHECK(accents[1].text == "fin");
  REQUIRE(shouted.size() == 1);
  CHECK(shouted[0].text == "ÉLÈVE");
}

TEST_CASE("paragraphLines puts a line on the baseline of its tallest run, and only that line") {
  auto mixed = textOf("small ");
  append(mixed, "big\n", 48);
  append(mixed, "small");

  const auto lines = linesOf(mixed);
  const auto small = linesOf(textOf("small\nsmall"));
  const auto big = linesOf(textOf("big", 48));

  REQUIRE(lines.size() == 2);
  CHECK(lines[0].ascender == big[0].ascender);
  REQUIRE(small.size() == 2);
  CHECK(lines[1].ascender == small[1].ascender);
}

TEST_CASE("paragraphLines leaves an inline view out of the characters it counts") {
  AttributedString string;
  append(string, AttributedString::Fragment::AttachmentCharacter());
  append(string, "one\ntwo");

  const auto lines = linesOf(string);

  REQUIRE(lines.size() == 2);
  CHECK(lines[1].text == "two");
}

TEST_CASE("paragraphLines answers in points whatever the scale") {
  const auto atOne = linesOf(textOf("Baseline", 48));
  const auto atTwoThirds = linesOf(textOf("Baseline", 48), kWide, {}, Float{2} / 3);

  REQUIRE(atOne.size() == 1);
  REQUIRE(atTwoThirds.size() == 1);
  CHECK(atTwoThirds[0].ascender == doctest::Approx(atOne[0].ascender).epsilon(0.05));
}

TEST_CASE("paragraphLines gives a paragraph with no text at most one line") {
  CHECK(linesOf(AttributedString{}).size() <= 1);
}

} // namespace rntizen
