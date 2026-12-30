#pragma once

#include "SemanticVersion.h"

#include <string>
#include <string_view>

namespace rnwebos {

/// The release a feed offers one kind of computer.
struct OfferedUpdate {
  SemanticVersion version;
  /// Where its installer is.
  std::string url;
  /// The minisign signature of the installer, as the text of its `.minisig` file.
  std::string signature;
};

/// Reads `json`, the feed at an app's `updates` address, for the computers it
/// calls `platform`, such as `windows-x86_64` (docs/windows.md, Updates).
/// Throws UpdateError naming what is wrong.
OfferedUpdate readUpdateFeed(const std::string &json, std::string_view platform);

} // namespace rnwebos
