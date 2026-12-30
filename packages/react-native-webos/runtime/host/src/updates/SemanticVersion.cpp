#include "SemanticVersion.h"

#include <algorithm>
#include <charconv>
#include <format>

namespace rnwebos {

namespace {

constexpr std::string_view kNameCharacters = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-";

std::vector<std::string_view> splitAtDots(std::string_view text) {
  std::vector<std::string_view> parts;
  for (std::size_t start = 0; start <= text.size();) {
    const auto end = std::min(text.find('.', start), text.size());
    parts.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return parts;
}

std::optional<std::uint64_t> numberIn(std::string_view text) {
  std::uint64_t number = 0;
  const auto *end = text.data() + text.size();
  const auto [stopped, error] = std::from_chars(text.data(), end, number);
  if (error != std::errc() || stopped != end) return std::nullopt;
  return number;
}

/// A number comes before a name, and numbers are in the order of their value.
std::weak_ordering compareIdentifiers(const std::string &left, const std::string &right) {
  const auto leftNumber = numberIn(left);
  const auto rightNumber = numberIn(right);
  if (leftNumber.has_value() && rightNumber.has_value()) return *leftNumber <=> *rightNumber;
  if (leftNumber.has_value()) return std::weak_ordering::less;
  if (rightNumber.has_value()) return std::weak_ordering::greater;
  return left <=> right;
}

} // namespace

std::optional<SemanticVersion> SemanticVersion::parse(std::string_view text) {
  text = text.substr(0, text.find('+'));
  const auto hyphen = text.find('-');
  const auto numbers = splitAtDots(text.substr(0, hyphen));
  SemanticVersion version;
  if (numbers.size() != version.release_.size()) return std::nullopt;
  for (std::size_t index = 0; index < numbers.size(); ++index) {
    const auto number = numberIn(numbers[index]);
    if (!number.has_value()) return std::nullopt;
    version.release_[index] = *number;
  }
  if (hyphen == std::string_view::npos) return version;
  for (const auto identifier : splitAtDots(text.substr(hyphen + 1))) {
    if (identifier.empty() || identifier.find_first_not_of(kNameCharacters) != std::string_view::npos) return std::nullopt;
    version.prerelease_.emplace_back(identifier);
  }
  return version;
}

std::string SemanticVersion::text() const {
  auto text = std::format("{}.{}.{}", release_[0], release_[1], release_[2]);
  char separator = '-';
  for (const auto &identifier : prerelease_) {
    text += separator + identifier;
    separator = '.';
  }
  return text;
}

std::weak_ordering SemanticVersion::operator<=>(const SemanticVersion &other) const {
  if (const auto order = release_ <=> other.release_; order != 0) return order;
  // A release comes after what led to it.
  if (prerelease_.empty() || other.prerelease_.empty()) return other.prerelease_.size() <=> prerelease_.size();
  const auto shared = std::min(prerelease_.size(), other.prerelease_.size());
  for (std::size_t index = 0; index < shared; ++index) {
    if (const auto order = compareIdentifiers(prerelease_[index], other.prerelease_[index]); order != 0) return order;
  }
  return prerelease_.size() <=> other.prerelease_.size();
}

} // namespace rnwebos
