#include "LogicalScreen.h"

#include <algorithm>
#include <atomic>
#include <cmath>

namespace rnwebos {

namespace {

std::atomic<facebook::react::Size> &designScreen() {
  static std::atomic screen{kDesignScreenSize};
  return screen;
}

std::atomic<facebook::react::Size> &currentScreen() {
  static std::atomic screen{designScreen().load()};
  return screen;
}

} // namespace

void setDesignScreen(facebook::react::Size size) {
  designScreen().store(size);
}

facebook::react::Float pointScaleFactor(facebook::react::Size windowSize) {
  if (windowSize.width <= 0 || windowSize.height <= 0) return 1;
  const auto design = designScreen().load();
  return std::min(windowSize.width / design.width, windowSize.height / design.height);
}

facebook::react::Size logicalScreenSize(facebook::react::Size windowSize) {
  if (windowSize.width <= 0 || windowSize.height <= 0) return designScreen().load();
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
