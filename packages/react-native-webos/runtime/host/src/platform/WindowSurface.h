#pragma once

#include "../views/PixelGeometry.h"

#include "include/core/SkSurface.h"
#include "include/gpu/ganesh/GrDirectContext.h"

namespace rnwebos {

/// What Skia draws with into the window whose framebuffer is the current one, of `size` pixels. Null when it cannot.
sk_sp<SkSurface> windowSurface(GrDirectContext &gpu, PixelSize size);

} // namespace rnwebos
