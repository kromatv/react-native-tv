#include "ParagraphView.h"

#include "../text/EvasTextMeasurer.h"
#include "ViewFixtures.test.h"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace rntizen {

namespace {

using facebook::react::AttributedString;
using facebook::react::Float;
using facebook::react::ParagraphShadowNode;
using facebook::react::ParagraphState;
using facebook::react::Size;
using facebook::react::TextAlignment;
using testing::filled;
using testing::frameOf;
using testing::kBlack;
using testing::place;

constexpr int kScreen = 240;
constexpr Float kMargin = 10;
constexpr Size kRoom{.width = kScreen - 2 * kMargin, .height = kScreen - 2 * kMargin};
constexpr Float kNaturalLine = std::numeric_limits<Float>::quiet_NaN();
constexpr Float kTightLine = 14;
constexpr Float kTallLine = 40;

AttributedString whiteText(const std::string &text, Float lineHeight = kNaturalLine) {
  facebook::react::TextAttributes attributes{};
  attributes.fontSize = 20;
  attributes.lineHeight = lineHeight;
  attributes.foregroundColor = facebook::react::colorFromRGBA(255, 255, 255, 255);
  AttributedString string;
  string.appendFragment({.string = text, .textAttributes = attributes, .parentShadowView = {}});
  return string;
}

AttributedString withBlackShadow(AttributedString string, Size offset) {
  auto &attributes = string.getFragments().front().textAttributes;
  attributes.textShadowColor = facebook::react::colorFromRGBA(0, 0, 0, 255);
  attributes.textShadowOffset = offset;
  attributes.textShadowRadius = 8;
  return string;
}

AttributedString aligned(AttributedString string, TextAlignment alignment) {
  string.getFragments().front().textAttributes.alignment = alignment;
  return string;
}

Size measured(const AttributedString &string) {
  return EvasTextMeasurer().measure(string, {}, kRoom, 1);
}

std::vector<std::uint32_t> pictureOf(const AttributedString &string, Size box) {
  const testing::TestCanvas canvas{kScreen};
  ComponentView root{canvas.evas(), 1};
  ParagraphView paragraph{canvas.evas(), 2};
  place(root, filled(0, 0, 0), frameOf(0, 0, kScreen, kScreen));
  paragraph.updateState(std::make_shared<ParagraphShadowNode::ConcreteState>(
      std::make_shared<ParagraphState>(ParagraphState{.attributedString = string, .paragraphAttributes = {}, .layoutManager = {}}),
      facebook::react::ShadowNodeFamily::Weak{}));
  place(paragraph, std::make_shared<facebook::react::ViewProps>(), frameOf(kMargin, kMargin, box.width, box.height));
  root.mountChild(paragraph, 0);
  root.mountAsRoot();
  std::vector<std::uint32_t> pixels;
  for (int y = 0; y < kScreen; ++y) {
    for (int x = 0; x < kScreen; ++x) pixels.push_back(canvas.pixel(x, y));
  }
  return pixels;
}

int inkBottom(const std::vector<std::uint32_t> &picture) {
  int bottom = -1;
  for (int index = 0; index < kScreen * kScreen; ++index) {
    if ((picture[index] & 0xFF) > 128) bottom = index / kScreen;
  }
  return bottom + 1;
}

} // namespace

TEST_CASE("a paragraph draws every line in the box it was measured for") {
  for (const auto *text : {"11:05", "one two three   \nfour", "one two three four five six seven eight nine ten"}) {
    CAPTURE(text);
    const auto string = whiteText(text);

    const auto picture = pictureOf(string, measured(string));

    CHECK(picture != std::vector<std::uint32_t>(kScreen * kScreen, kBlack));
    CHECK(picture == pictureOf(string, kRoom));
  }
}

TEST_CASE("a shadow leaves a paragraph's text where it is") {
  for (const auto lineHeight : {kNaturalLine, kTightLine, kTallLine}) {
    for (const auto offset : {Size{.width = 0, .height = 0}, Size{.width = 0, .height = 1}, Size{.width = -2, .height = -2}}) {
      for (const auto *text : {"11:05", "one two three\nfour", "one two three four five six seven eight nine ten"}) {
        CAPTURE(lineHeight);
        CAPTURE(offset.height);
        CAPTURE(text);
        const auto plain = whiteText(text, lineHeight);
        const auto shadowed = withBlackShadow(plain, offset);

        CHECK(pictureOf(shadowed, measured(shadowed)) == pictureOf(plain, measured(plain)));
      }
    }
  }
}

TEST_CASE("a shadow leaves an aligned paragraph's text where it is") {
  for (const auto alignment : {TextAlignment::Center, TextAlignment::Right}) {
    const auto plain = aligned(whiteText("one two three\nfour"), alignment);
    const auto shadowed = withBlackShadow(plain, {.width = 1, .height = 1});

    CHECK(pictureOf(shadowed, kRoom) == pictureOf(plain, kRoom));
  }
}

TEST_CASE("the baseline a paragraph aligns on is where its letters stand") {
  for (const Float fontSize : {Float{16}, Float{20}, Float{33}, Float{48}}) {
    for (const auto lineHeight : {kNaturalLine, fontSize * 0.8F, fontSize * 2}) {
      CAPTURE(fontSize);
      CAPTURE(lineHeight);
      auto string = whiteText("HHH", lineHeight);
      string.getFragments().front().textAttributes.fontSize = fontSize;

      const auto lines = EvasTextMeasurer().measureLines(string, {}, kRoom);

      REQUIRE(lines.size() == 1);
      CHECK(std::abs(lines[0].ascender - (inkBottom(pictureOf(string, measured(string))) - kMargin)) <= 1);
    }
  }
}

} // namespace rntizen
