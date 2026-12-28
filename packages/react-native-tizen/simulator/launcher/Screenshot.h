#pragma once

#include <filesystem>

namespace rntizen::simulator {

/// Writes what the TV shows to the PNG file `path`, which appears whole. Main thread only.
void saveScreenshot(const std::filesystem::path &path);

} // namespace rntizen::simulator
