#pragma once

#include "../text/TextblockMarkup.h"
#include "NinePatch.h"
#include "PixelGeometry.h"

#include <Evas.h>

namespace rntizen {

/// How far `textblock` has to reach past `box`, the box its `content` was
/// measured for, for the text to land in it: the insets of its shadows, which
/// Evas takes from the width it wraps at and the measurer leaves out, and the
/// gap above a tight first line (efl-rendering.md section 5). Lays the
/// textblock out around `box`. Main thread only.
Edges textblockRoom(Evas_Object *textblock, const TextblockContent &content, const PixelRect &box);

} // namespace rntizen
