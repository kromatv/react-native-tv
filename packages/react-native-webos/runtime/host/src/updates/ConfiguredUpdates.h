#pragma once

#include "../HostConfig.h"

#include <filesystem>

namespace rnwebos {

/// Follows the updates `config` asks for, kept in `directory`: none when it asks
/// for none, or nothing can replace this copy of the app where it is. True when
/// it installs one now, and this program has nothing left to do.
bool startUpdates(const HostConfig &config, const std::filesystem::path &directory);

/// Installs the update that waits, if any, now that the app has ended.
void finishUpdates();

} // namespace rnwebos
