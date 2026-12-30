#include "UpdateFeed.h"

#include "../network/Base64.h"
#include "UpdateError.h"

#include <folly/json.h>

#include <format>
#include <stdexcept>

namespace rnwebos {

namespace {

folly::dynamic parsed(const std::string &json) {
  try {
    return folly::parseJson(json);
  } catch (const std::runtime_error &) {
    throw UpdateError("the feed is not JSON");
  }
}

std::string requireText(const folly::dynamic &object, std::string_view field) {
  const auto *value = object.isObject() ? object.get_ptr(field) : nullptr;
  if (value == nullptr || !value->isString()) throw UpdateError(std::format("the feed has no `{}`", field));
  return value->getString();
}

std::string decodedSignature(const std::string &encoded) {
  try {
    return decodeBase64(encoded);
  } catch (const std::invalid_argument &) {
    throw UpdateError("`signature` is not the base64 of a signature file");
  }
}

} // namespace

OfferedUpdate readUpdateFeed(const std::string &json, std::string_view platform) {
  const auto feed = parsed(json);
  const auto text = requireText(feed, "version");
  const auto version = SemanticVersion::parse(text);
  if (!version) throw UpdateError(std::format("`{}` is not a version such as 1.2.3", text));
  const auto *platforms = feed.get_ptr("platforms");
  const auto *release = platforms != nullptr && platforms->isObject() ? platforms->get_ptr(platform) : nullptr;
  if (release == nullptr) throw UpdateError(std::format("the feed offers nothing for {}", platform));
  return {
      .version = *version,
      .url = requireText(*release, "url"),
      .signature = decodedSignature(requireText(*release, "signature")),
  };
}

} // namespace rnwebos
