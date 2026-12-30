#pragma once

#include <filesystem>
#include <stop_token>
#include <string>

namespace rnwebos {

/// Fetches `url` over TLS 1.2 or later, or plain HTTP, and returns the body;
/// throws NetworkError naming the URL when the server is unreachable or
/// answers anything but 200, and within a second of `stop`.
std::string httpGet(const std::string &url, const std::stop_token &stop = {});

/// Fetches `url` into `file`, replacing it, as `httpGet` does but for as long
/// as something arrives. What a failed one wrote stays there.
void httpGetFile(const std::string &url, const std::filesystem::path &file, const std::stop_token &stop = {});

} // namespace rnwebos
