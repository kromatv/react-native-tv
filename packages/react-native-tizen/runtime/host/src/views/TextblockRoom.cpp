#include "TextblockRoom.h"

#include "../text/LineSpan.h"

namespace rntizen {

Edges textblockRoom(Evas_Object *textblock, const TextblockContent &content, const PixelRect &box) {
  Edges room;
  if (!content.hasShadow && !content.tightLineShift.has_value()) return room;
  setGeometry(textblock, box);
  if (content.hasShadow) {
    evas_object_textblock_style_insets_get(textblock, &room.left, &room.right, &room.top, &room.bottom);
    setGeometry(textblock, inflated(box, room.left, 0, room.right, 0));
  }
  const auto firstLineTop = lineSpan(textblock, 1).top;
  if (content.tightLineShift.has_value()) {
    room.top = firstLineTop;
  } else if (firstLineTop == 0) {
    // Evas moves the first line down by the top inset only when it moves it
    // down for the font's maximum ascent too.
    room.top = 0;
  }
  return room;
}

} // namespace rntizen
