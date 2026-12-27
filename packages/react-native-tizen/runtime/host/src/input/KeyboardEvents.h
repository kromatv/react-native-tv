#pragma once

#include "ImeSession.h"

#include <folly/dynamic.h>
#include <react/renderer/graphics/Size.h>

#include <functional>
#include <string>

namespace rntizen {

/// Tells JavaScript's `Keyboard` about the on-screen keyboard of a window of
/// `windowSize` pixels with Android's events: `keyboardDidShow` when it opens
/// or changes place, `keyboardDidHide` when it closes. A Samsung TV empties the
/// frame of an open keyboard just before it closes it: that sends nothing
/// (docs/reference/text-input.md, section 2).
ImePanelListener keyboardEvents(
    facebook::react::Size windowSize,
    std::function<void(const std::string &eventName, folly::dynamic payload)> emit);

} // namespace rntizen
