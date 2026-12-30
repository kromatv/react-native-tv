#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace rnwebos {

/// `text` with its percent escapes decoded; a `%` that starts none stays as it is.
std::string percentDecoded(std::string_view text);

/// The absolute `path` as a `file://` URI, one that starts with a drive of Windows included.
std::string fileUri(std::string_view path);

/// The path a `file://` URI names on this computer; nullopt for any other URI.
std::optional<std::string> pathOfFileUri(std::string_view uri);

} // namespace rnwebos
