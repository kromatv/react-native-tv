#pragma once

#include "views/ImagePosition.h"

#include <folly/dynamic.h>

namespace rnwebos::expo {

/// Reads expo-image's `contentPosition`: one horizontal and one vertical
/// distance, each a number of points or a percentage string. An edge it does
/// not name, or that cannot be read, is centered.
ImagePosition contentPositionFrom(const folly::dynamic &value);

} // namespace rnwebos::expo
