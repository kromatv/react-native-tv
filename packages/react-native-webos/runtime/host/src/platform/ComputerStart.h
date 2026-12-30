#pragma once

#include <string>
#include <string_view>

namespace rnwebos {

/// What a program has to settle on a computer before it opens its window: where
/// its logs go, and whether it already runs. False when a copy of the app
/// `resourceDir` belongs to does, whose window comes to the front, or when an
/// update is being installed: this program has nothing left to do. Throws
/// HostConfigError.
bool startOnComputer(std::string_view resourceDir);

/// What is left to do on a computer once the window is gone: installing an update.
void endOnComputer();

/// Shows why the app cannot start, where its logs would be the only trace of it.
void tellStartFailed(const std::string &reason);

} // namespace rnwebos
