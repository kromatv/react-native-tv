#include "ParagraphView.h"

#include "../mounting/ComponentViewRegistry.h"
#include "../text/LineClamp.h"
#include "TextblockRoom.h"

#include <cmath>

namespace rntizen {

ParagraphView::ParagraphView(Evas *evas, facebook::react::Tag tag)
    : ComponentView(evas, tag), textblock_(evas_object_textblock_add(evas)), style_(evas_textblock_style_new()) {
  evas_object_textblock_style_set(textblock_, style_);
  evas_object_pass_events_set(textblock_, EINA_TRUE);
  addMember(textblock_, true);
}

ParagraphView::~ParagraphView() {
  evas_object_del(textblock_);
  evas_textblock_style_free(style_);
}

void ParagraphView::updateState(const facebook::react::State::Shared &state) {
  if (!state) return;
  paragraph_ = std::static_pointer_cast<const facebook::react::ParagraphShadowNode::ConcreteState>(state);
  applyContent();
}

void ParagraphView::updateLayout(const facebook::react::LayoutMetrics &layoutMetrics) {
  const bool rescaled = layoutMetrics.pointScaleFactor != contentScale_;
  ComponentView::updateLayout(layoutMetrics);
  if (rescaled) applyContent();
}

void ParagraphView::applyContent() {
  if (!paragraph_) return;
  contentScale_ = layoutMetrics().pointScaleFactor;
  const auto &paragraph = paragraph_->getData();
  content_ = textblockContent(paragraph.attributedString, paragraph.paragraphAttributes, pointScale());
  room_.reset();
  evas_textblock_style_set(style_, content_.style.c_str());
  evas_object_textblock_text_markup_set(textblock_, content_.markup.c_str());
  clampedWidth_ = -1;
  clamped_ = false;
  layoutMembers();
}

void ParagraphView::layoutMembers() {
  const auto &box = canvasRect();
  const auto scale = pointScale();
  const auto content = layoutMetrics().getContentFrame();
  const PixelRect text{
      .x = box.x + toPixels(content.origin.x, scale),
      .y = box.y + toPixels(content.origin.y, scale),
      .width = static_cast<Evas_Coord>(std::ceil(content.size.width * scale)),
      .height = static_cast<Evas_Coord>(std::ceil(content.size.height * scale)),
  };
  if (!room_.has_value() && text.width > 0) room_ = textblockRoom(textblock_, content_, text);
  const auto room = room_.value_or(Edges{});
  auto frame = inflated(text, room.left, room.top, room.right, room.bottom);
  frame.y += content_.tightLineShift.value_or(0);
  setGeometry(textblock_, frame);
  if (!paragraph_ || text.width <= 0 || text.width == clampedWidth_) return;
  const auto &attributes = paragraph_->getData().paragraphAttributes;
  if (attributes.maximumNumberOfLines <= 1) return;
  if (clamped_) evas_object_textblock_text_markup_set(textblock_, content_.markup.c_str());
  clampLines(textblock_, attributes.maximumNumberOfLines, attributes.ellipsizeMode != facebook::react::EllipsizeMode::Clip);
  clampedWidth_ = text.width;
  clamped_ = true;
}

RN_TIZEN_COMPONENT_VIEW("Paragraph", ParagraphView);

} // namespace rntizen
