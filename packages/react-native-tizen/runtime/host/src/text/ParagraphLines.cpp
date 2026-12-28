#include "ParagraphLines.h"

#include "LineSpan.h"
#include "TextCase.h"
#include "TextblockFormat.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace rntizen {

namespace {

using facebook::react::AttributedString;
using facebook::react::Float;
using facebook::react::TextTransform;

using Cursor = std::unique_ptr<Evas_Textblock_Cursor, decltype(&evas_textblock_cursor_free)>;

struct Character {
  std::string bytes;
  FontMetrics font;
};

struct CharacterRange {
  std::size_t begin{0};
  std::size_t end{0};
};

std::size_t sequenceBytes(unsigned char lead) {
  if (lead < 0xC0) return 1;
  if (lead < 0xE0) return 2;
  if (lead < 0xF0) return 3;
  return 4;
}

// One entry per position of a textblock cursor: Evas counts code points, a
// line break included (efl-rendering.md section 5).
std::vector<Character> shownCharacters(const AttributedString &attributedString, Float scale) {
  std::vector<Character> characters;
  for (const auto &fragment : attributedString.getFragments()) {
    if (fragment.isAttachment()) continue;
    const auto &attributes = fragment.textAttributes;
    const auto text = transformedText(fragment.string, attributes.textTransform.value_or(TextTransform::None));
    const auto font = runFontMetrics(attributes, scale);
    for (std::size_t index = 0; index < text.size(); index += characters.back().bytes.size()) {
      characters.push_back({.bytes = text.substr(index, sequenceBytes(static_cast<unsigned char>(text[index]))), .font = font});
    }
  }
  return characters;
}

CharacterRange lineRange(Evas_Textblock_Cursor *cursor, int line, std::size_t count) {
  evas_textblock_cursor_line_set(cursor, line);
  evas_textblock_cursor_line_char_first(cursor);
  const auto first = static_cast<std::size_t>(std::max(0, evas_textblock_cursor_pos_get(cursor)));
  evas_textblock_cursor_line_char_last(cursor);
  const auto last = static_cast<std::size_t>(std::max(0, evas_textblock_cursor_pos_get(cursor)));
  return {.begin = std::min(first, count), .end = std::min(last + 1, count)};
}

bool isSpace(const Character &character) {
  return character.bytes == " " || character.bytes == "\n" || character.bytes == "\t";
}

std::string lineText(const std::vector<Character> &characters, CharacterRange range) {
  while (range.end > range.begin && isSpace(characters[range.end - 1])) --range.end;
  std::string text;
  for (auto index = range.begin; index < range.end; ++index) text += characters[index].bytes;
  return text;
}

// A line reaches as far above and below its baseline as its tallest run, and
// Evas shares a `lineHeight` out in that proportion (efl-rendering.md
// section 5): its height and its runs' fonts place its baseline.
Evas_Coord lineAscent(const std::vector<Character> &characters, CharacterRange range, Evas_Coord height) {
  if (characters.empty()) return height;
  if (range.begin == range.end) range = {.begin = characters.size() - 1, .end = characters.size()};
  FontMetrics tallest;
  for (auto index = range.begin; index < range.end; ++index) {
    tallest.ascent = std::max(tallest.ascent, characters[index].font.ascent);
    tallest.descent = std::max(tallest.descent, characters[index].font.descent);
  }
  const auto natural = tallest.ascent + tallest.descent;
  return natural > 0 ? height * tallest.ascent / natural : height;
}

} // namespace

facebook::react::LinesMeasurements paragraphLines(Evas_Object *textblock, const ParagraphText &text, Float scale) {
  const auto points = [scale](Evas_Coord pixels) { return static_cast<Float>(pixels) / scale; };
  const auto characters = shownCharacters(text.attributedString, scale);
  const auto paragraphTop = text.tightLineShift.has_value() ? lineSpan(textblock, 1).top : 0;
  const auto shift = text.tightLineShift.value_or(0);
  const Cursor cursor(evas_object_textblock_cursor_new(textblock), &evas_textblock_cursor_free);
  facebook::react::LinesMeasurements lines;
  Evas_Coord top = paragraphTop;
  for (int line = 0; text.maxLines <= 0 || line < text.maxLines; ++line) {
    Evas_Coord x = 0;
    Evas_Coord y = 0;
    Evas_Coord width = 0;
    Evas_Coord height = 0;
    if (!evas_object_textblock_line_number_geometry_get(textblock, line, &x, &y, &width, &height)) break;
    const auto range = lineRange(cursor.get(), line, characters.size());
    const auto bottom = y + height;
    const auto baseline = y + shift + lineAscent(characters, range, height);
    lines.emplace_back(
        lineText(characters, range),
        facebook::react::Rect{
            .origin = {.x = points(x), .y = points(top - paragraphTop)},
            .size = {.width = points(width), .height = points(bottom - top)}},
        points(bottom - baseline),
        Float{0},
        points(baseline - top),
        Float{0});
    top = bottom;
  }
  return lines;
}

} // namespace rntizen
