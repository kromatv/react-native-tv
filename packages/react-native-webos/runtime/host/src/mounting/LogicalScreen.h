#pragma once

#include <react/renderer/graphics/Size.h>

namespace rnwebos {

/// The screen every app is designed for, in points, and what one is until its
/// window is open (docs/decisions.md, "One logical 1920x1080 screen").
inline constexpr facebook::react::Size kDesignScreenSize{.width = 1920, .height = 1080};

/// Designs what this program draws for a screen of `size` points instead, such as a small window's own.
/// Call it before the window opens.
void setDesignScreen(facebook::react::Size size);

/// Device pixels per point in a window of `windowSize` pixels: the largest
/// scale at which the design's screen fits, 2/3 in a 1280x720 window.
facebook::react::Float pointScaleFactor(facebook::react::Size windowSize);

/// The points an app lays out for in a window of `windowSize` pixels: the
/// design's screen, and what a window of another shape has beside it, so
/// 1920x1200 in a 1280x800 window.
facebook::react::Size logicalScreenSize(facebook::react::Size windowSize);

/// The points of the app's one window, for what is laid out before a surface
/// says its size, such as a modal. Any thread.
facebook::react::Size currentLogicalScreen();
void setCurrentLogicalScreen(facebook::react::Size windowSize);

} // namespace rnwebos
