#pragma once

#include <filesystem>

namespace rnwebos {

/// The directory the program's executable is in.
std::filesystem::path executableDirectory();

/// Where the programs of this user keep their data on this computer, a
/// directory for each; empty when the system does not say.
std::filesystem::path userDataDirectory();

} // namespace rnwebos
