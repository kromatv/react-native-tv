#pragma once

#include "SemanticVersion.h"

#include <filesystem>
#include <optional>
#include <string_view>

namespace rnwebos {

/// The updates an app holds, each the installer of one version, or its app on a
/// Mac, in a directory of their own. One that is there is whole and was checked.
class UpdateStore final {
 public:
  explicit UpdateStore(std::filesystem::path directory);

  /// The newest version that waits to be installed.
  std::optional<SemanticVersion> waiting() const;
  std::filesystem::path installerOf(const SemanticVersion &version) const;

  /// Where `version` is written until `keep` makes it wait, in place of any older one.
  std::filesystem::path beginDownload(const SemanticVersion &version) const;
  void keep(const SemanticVersion &version) const;

  /// Removes what is no newer than `installed`, and what a download left behind.
  void forgetUpTo(const SemanticVersion &installed) const;

  /// True the first time it is called for `version`, whichever run of the app calls.
  bool isFirstTry(const SemanticVersion &version) const;

 private:
  std::filesystem::path fileOf(const SemanticVersion &version, std::string_view extension) const;

  std::filesystem::path directory_;
};

} // namespace rnwebos
