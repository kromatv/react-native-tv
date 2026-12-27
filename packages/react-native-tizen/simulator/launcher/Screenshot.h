#pragma once

#include <string>

namespace rntizen::simulator {

/// Writes what the TV shows to the PNG file `path`, which appears whole. Main thread only.
void saveScreenshot(const std::string &path);

} // namespace rntizen::simulator
