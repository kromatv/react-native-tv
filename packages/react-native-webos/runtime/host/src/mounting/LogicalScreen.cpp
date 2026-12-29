#include "LogicalScreen.h"

#include <algorithm>
#include <atomic>
#include <cmath>

namespace rnwebos {

namespace {

std::atomic<facebook::react::Size> &currentScreen() {
  static std::atomic screen{kDesignScreenSize};
  return screen;
}

} // namespace

facebook::react::Float pointScaleFactor(facebook::react::Size windowSize) {
  if (windowSize.width <= 0 || windowSize.height <= 0) return 1;
  return std::min(windowSize.width / kDesignScreenSize.width, windowSize.height / kDesignScreenSize.height);
}

facebook::react::Size logicalScreenSize(facebook::react::Size windowSize) {
  if (windowSize.width <= 0 || windowSize.height <= 0) return kDesignScreenSize;
  const auto scale = pointScaleFactor(windowSize);
  return {.width = std::round(windowSize.width / scale), .height = std::round(windowSize.height / scale)};
}

facebook::react::Size currentLogicalScreen() {
  return currentScreen().load();
}

void setCurrentLogicalScreen(facebook::react::Size windowSize) {
  currentScreen().store(logicalScreenSize(windowSize));
}

} // namespace rnwebos
