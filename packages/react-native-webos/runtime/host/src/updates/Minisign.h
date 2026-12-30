#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace rnwebos {

/// Checks that `file` is the one the owner of `publicKey` signed, with
/// `signature`, the text of a `.minisig` file, and returns its trusted comment.
/// `publicKey` is the last line of a `.pub` file. Throws UpdateError otherwise
/// (docs/reference/windows-computer.md, section 5).
std::string checkSignature(
    const std::filesystem::path &file, std::string_view signature, std::string_view publicKey);

} // namespace rnwebos
