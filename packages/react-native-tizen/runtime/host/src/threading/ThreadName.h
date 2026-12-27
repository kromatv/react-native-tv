#pragma once

#include <string>

namespace rntizen {

/// Names the calling thread for a debugger, `/proc` and a crash report. Linux
/// keeps the first 15 characters.
void nameThisThread(const std::string &name);

} // namespace rntizen
