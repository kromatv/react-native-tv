#include "UriBytes.h"

#include "../../network/Base64.h"
#include "../../network/FileUri.h"

#include <fstream>
#include <iterator>
#include <stdexcept>

namespace rnwebos {

namespace {

std::optional<std::string> fileBytes(const std::string &path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) return std::nullopt;
  std::string bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
  if (file.bad()) return std::nullopt;
  return bytes;
}

std::optional<std::string> dataBytes(std::string_view rest) {
  const auto comma = rest.find(',');
  if (comma == std::string_view::npos) return std::nullopt;
  const auto data = rest.substr(comma + 1);
  if (!rest.substr(0, comma).ends_with(";base64")) return percentDecoded(data);
  try {
    return decodeBase64(percentDecoded(data));
  } catch (const std::invalid_argument &) {
    return std::nullopt;
  }
}

} // namespace

std::optional<std::string> uriBytes(std::string_view uri) {
  constexpr std::string_view data = "data:";
  if (const auto path = pathOfFileUri(uri)) return fileBytes(*path);
  if (uri.starts_with(data)) return dataBytes(uri.substr(data.size()));
  return std::nullopt;
}

} // namespace rnwebos
