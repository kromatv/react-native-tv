#pragma once

#include <string>

namespace rnwebos {

/// Keeps the screen on for `reason` until `releaseScreen` takes it back; the
/// screen may dim once no reason is left. Main thread only.
void holdScreen(const std::string &reason);
void releaseScreen(const std::string &reason);

} // namespace rnwebos
