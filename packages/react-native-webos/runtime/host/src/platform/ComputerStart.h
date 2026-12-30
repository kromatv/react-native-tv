#pragma once

#include <string>

namespace rnwebos {

/// What a program has to settle on a computer before it opens its window: where
/// its logs go, and whether it already runs. False when a copy of the app
/// `resourceDir` belongs to does: its window comes to the front, and this
/// program has nothing left to do. Throws HostConfigError.
bool startOnComputer(const std::string &resourceDir);

/// Shows why the app cannot start, where its logs would be the only trace of it.
void tellStartFailed(const std::string &reason);

} // namespace rnwebos
