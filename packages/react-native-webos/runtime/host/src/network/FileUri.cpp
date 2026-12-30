#include "FileUri.h"

#include <format>

namespace rnwebos {

namespace {

constexpr std::string_view kScheme = "file://";
constexpr std::string_view kThisComputer = "localhost";

int hexValue(char digit) {
  if (digit >= '0' && digit <= '9') return digit - '0';
  if (digit >= 'a' && digit <= 'f') return digit - 'a' + 10;
  if (digit >= 'A' && digit <= 'F') return digit - 'A' + 10;
  return -1;
}

std::optional<char> escapedByte(std::string_view text, std::size_t index) {
  if (text[index] != '%' || index + 2 >= text.size()) return std::nullopt;
  const int high = hexValue(text[index + 1]);
  const int low = hexValue(text[index + 2]);
  if (high < 0 || low < 0) return std::nullopt;
  return static_cast<char>(high * 16 + low);
}

bool isEscaped(char character) {
  const auto byte = static_cast<unsigned char>(character);
  return byte <= 0x20 || byte >= 0x7f || character == '%' || character == '#' || character == '?';
}

bool startsWithDrive(std::string_view path) {
  if (path.size() < 2 || path[1] != ':') return false;
  return (path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z');
}

} // namespace

std::string percentDecoded(std::string_view text) {
  std::string decoded;
  decoded.reserve(text.size());
  std::size_t index = 0;
  while (index < text.size()) {
    if (const auto byte = escapedByte(text, index); byte.has_value()) {
      decoded += *byte;
      index += 3;
    } else {
      decoded += text[index];
      ++index;
    }
  }
  return decoded;
}

std::string fileUri(std::string_view path) {
  std::string uri(kScheme);
  if (startsWithDrive(path)) uri += '/';
  for (const char character : path) {
    if (isEscaped(character)) {
      uri += std::format("%{:02X}", static_cast<unsigned char>(character));
    } else {
      uri += character;
    }
  }
  return uri;
}

std::optional<std::string> pathOfFileUri(std::string_view uri) {
  if (!uri.starts_with(kScheme)) return std::nullopt;
  uri.remove_prefix(kScheme.size());
  if (uri.starts_with(kThisComputer)) uri.remove_prefix(kThisComputer.size());
  if (!uri.starts_with('/')) return std::nullopt;
  auto path = percentDecoded(uri.substr(0, uri.find_first_of("?#")));
  if (startsWithDrive(std::string_view(path).substr(1))) path.erase(0, 1);
  return path;
}

} // namespace rnwebos
