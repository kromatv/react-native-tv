#pragma once

#include "../views/PixelGeometry.h"

#include <filesystem>
#include <optional>
#include <vector>

namespace rnwebos {

/// Where a window is on the desktop, and how its owner left it.
struct WindowPlace {
  /// Its place when it neither fills the screen nor is maximized, in the desktop's points.
  PixelRect area;
  bool maximized{false};
  bool fullscreen{false};

  bool operator==(const WindowPlace &) const = default;
};

/// The place kept in `file`, or nothing when there is none that reads.
std::optional<WindowPlace> readWindowPlace(const std::filesystem::path &file);
void writeWindowPlace(const std::filesystem::path &file, const WindowPlace &place);

/// What the title bar and the borders of a window add to each side of its content.
struct WindowBorders {
  int top{0};
  int left{0};
  int bottom{0};
  int right{0};
};

/// The part of `screen` a window's content fills with its `borders` on the screen too.
PixelRect insideBorders(const PixelRect &screen, const WindowBorders &borders);

/// The middle of `screen`, at `size` or as much of it as fits.
PixelRect centeredIn(const PixelRect &screen, PixelSize size);

/// Whether enough of `area` is on one of `screens` to take hold of the window: a
/// display it was left on may be gone.
bool isReachable(const PixelRect &area, const std::vector<PixelRect> &screens);

} // namespace rnwebos
