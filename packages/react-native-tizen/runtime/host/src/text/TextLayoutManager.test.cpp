#include <react/renderer/textlayoutmanager/TextLayoutManager.h>

#include <react/renderer/textlayoutmanager/TextLayoutManagerExtended.h>
#include <react/renderer/textlayoutmanager/TextMeasurer.h>

#include <doctest/doctest.h>

#include <memory>

namespace facebook::react {

namespace {

class CountingMeasurer final : public TextMeasurer {
 public:
  Size measure(const AttributedString &, const ParagraphAttributes &, Size, Float) const override {
    ++calls;
    return {.width = 300, .height = 40};
  }

  LinesMeasurements measureLines(const AttributedString &, const ParagraphAttributes &, Size size) const override {
    ++lineCalls;
    return {LineMeasurement("Hello", {.origin = {}, .size = {.width = size.width, .height = 24}}, 5, 0, 19, 0)};
  }

  mutable int calls{0};
  mutable int lineCalls{0};
};

AttributedString paragraphWithAttachment() {
  AttributedString string;
  string.appendFragment({.string = "Hello", .textAttributes = {}, .parentShadowView = {}});
  string.appendFragment(
      {.string = AttributedString::Fragment::AttachmentCharacter(), .textAttributes = {}, .parentShadowView = {}});
  return string;
}

} // namespace

TEST_CASE("TextLayoutManager measures through the host's measurer once, clamps the size and lists attachments") {
  const auto measurer = std::make_shared<CountingMeasurer>();
  const auto context = std::make_shared<ContextContainer>();
  context->insert(TextMeasurer::contextKey, std::shared_ptr<const TextMeasurer>(measurer));
  const TextLayoutManager manager(context);
  const AttributedStringBox text(paragraphWithAttachment());
  LayoutConstraints constraints{};
  constraints.maximumSize = {.width = 200, .height = 100};

  const auto first = manager.measure(text, {}, {}, constraints);
  const auto second = manager.measure(text, {}, {}, constraints);

  CHECK(measurer->calls == 1);
  CHECK(first.size == Size{.width = 200, .height = 40});
  CHECK(second.size == first.size);
  REQUIRE(first.attachments.size() == 1);
  CHECK(first.attachments[0].isClipped);
}

TEST_CASE("TextLayoutManager measures a paragraph's lines once for a size, for onTextLayout and the baseline") {
  const auto measurer = std::make_shared<CountingMeasurer>();
  const auto context = std::make_shared<ContextContainer>();
  context->insert(TextMeasurer::contextKey, std::shared_ptr<const TextMeasurer>(measurer));
  const TextLayoutManager manager(context);
  const AttributedStringBox text(paragraphWithAttachment());

  const auto lines = manager.measureLines(text, {}, {.width = 200, .height = 100});
  manager.measureLines(text, {}, {.width = 200, .height = 100});
  manager.measureLines(text, {}, {.width = 300, .height = 100});

  CHECK(TextLayoutManagerExtended::supportsLineMeasurement());
  CHECK(measurer->lineCalls == 2);
  REQUIRE(lines.size() == 1);
  CHECK(LineMeasurement::baseline(lines) == 19);
  CHECK(lines[0].frame.size.width == 200);
}

} // namespace facebook::react
