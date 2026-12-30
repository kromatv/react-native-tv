#pragma once

#include "AppUpdates.h"

#include <filesystem>

namespace rnwebos {

/// Runs the installer of the app with no window. It waits for the program to end.
bool startUpdateInstaller(const std::filesystem::path &installer, AfterInstall after);

/// Whether the app closes because the computer does, or its user signs out: too late to install.
bool isSessionEnding();

} // namespace rnwebos
