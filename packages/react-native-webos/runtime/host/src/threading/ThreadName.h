#pragma once

#include <string_view>

namespace rnwebos {

/// Names the calling thread for a debugger, `/proc` and a crash report. Linux
/// keeps the first 15 characters.
void nameThisThread(std::string_view name);

} // namespace rnwebos
