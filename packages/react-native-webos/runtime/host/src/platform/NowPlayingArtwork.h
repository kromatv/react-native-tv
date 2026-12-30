#pragma once

#include <filesystem>
#include <stop_token>
#include <string>

namespace rnwebos {

/// Writes the picture at `url`, HTTP or a file's, into `file` as a PNG a panel
/// has room for: no computer reads every format the app does. Throws when there
/// is no picture, and within a second of `stop`.
void fetchArtwork(const std::string &url, const std::filesystem::path &file, const std::stop_token &stop);

} // namespace rnwebos
