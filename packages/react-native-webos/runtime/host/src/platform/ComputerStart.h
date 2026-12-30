#pragma once

#include "../HostConfig.h"

#include <string_view>

namespace rnwebos {

/// What a program has to settle on a computer before it opens its window: where
/// its logs go, and whether it already runs. False when a copy of the app of
/// `config` does, whose window comes to the front, or when an update is being
/// installed: this program has nothing left to do. An installer and its app
/// run beside each other.
bool startOnComputer(const HostConfig &config);

/// What is left to do on a computer once the window is gone: installing an update.
void endOnComputer();

/// Shows why the app cannot start, where its logs would be the only trace of it.
void tellStartFailed(std::string_view reason);

} // namespace rnwebos
