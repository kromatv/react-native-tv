#pragma once

#include <filesystem>

namespace rnwebos {

/// Keeps what the app writes to its standard error in `log.txt` of `directory`,
/// this start's, and the start's before in `log.previous.txt`. Does nothing
/// when a terminal or the program that started the app already takes it.
void keepLogsIn(const std::filesystem::path &directory);

} // namespace rnwebos
