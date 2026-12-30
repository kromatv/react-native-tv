#pragma once

#include <array>
#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace rnwebos {

/// A version such as `1.2.3` or `1.2.3-beta.4`, ordered as https://semver.org says.
class SemanticVersion final {
 public:
  /// Nothing when `text` is not a version. Its build metadata, after a `+`, is left out.
  static std::optional<SemanticVersion> parse(std::string_view text);

  /// The version as it is written: digits, letters, dots and hyphens, which any file name can hold.
  std::string text() const;

  std::weak_ordering operator<=>(const SemanticVersion &other) const;
  bool operator==(const SemanticVersion &) const = default;

 private:
  std::array<std::uint64_t, 3> release_{};
  std::vector<std::string> prerelease_;
};

} // namespace rnwebos
