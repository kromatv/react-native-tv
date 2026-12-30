#pragma once

#include "AppUpdates.h"

#include <filesystem>

namespace rnwebos {

/// Installs an update with no window. On Windows the installer waits for the
/// program to end; on a Mac the new app is in place when this returns.
bool startUpdateInstaller(const std::filesystem::path &installer, AfterInstall after);

/// Whether this copy of the app can be replaced where it is: one an installer put
/// there on Windows, and on a Mac one its user may write, so not on a disk image.
bool canInstallUpdates();

/// Whether the app closes because the computer does, or its user signs out: too late to install.
bool isSessionEnding();

} // namespace rnwebos
