#include "UpdateError.h"
#include "UpdateFeed.h"

#include <doctest/doctest.h>

namespace rnwebos {

TEST_CASE("readUpdateFeed reads the release for its computer") {
  const auto update = readUpdateFeed(R"({
    "version": "1.3.0-beta.2", "notes": "Faster", "pub_date": "2026-12-29T00:00:00Z",
    "platforms": {
      "darwin-aarch64": {"signature": "", "url": "https://example.com/Demo.app.tar.gz"},
      "windows-x86_64": {"signature": "c2lnbmVk", "url": "https://example.com/Demo-setup.exe"}
    }
  })", "windows-x86_64");

  CHECK(update.version.text() == "1.3.0-beta.2");
  CHECK(update.url == "https://example.com/Demo-setup.exe");
  CHECK(update.signature == "signed");
}

TEST_CASE("readUpdateFeed names what is wrong with a feed") {
  const auto read = [](const char *json) { return readUpdateFeed(json, "windows-x86_64"); };

  CHECK_THROWS_WITH_AS(read("<html>"), "the feed is not JSON", UpdateError);
  CHECK_THROWS_WITH_AS(read("[]"), "the feed has no `version`", UpdateError);
  CHECK_THROWS_WITH_AS(read(R"({"version": 3})"), "the feed has no `version`", UpdateError);
  CHECK_THROWS_WITH_AS(read(R"({"version": "../1"})"), "`../1` is not a version such as 1.2.3", UpdateError);
  CHECK_THROWS_WITH_AS(read(R"({"version": "1.2.3"})"), "the feed offers nothing for windows-x86_64", UpdateError);
  CHECK_THROWS_WITH_AS(
      read(R"({"version": "1.2.3", "platforms": {"linux-x86_64": {}}})"),
      "the feed offers nothing for windows-x86_64", UpdateError);
  CHECK_THROWS_WITH_AS(
      read(R"({"version": "1.2.3", "platforms": {"windows-x86_64": {"url": "https://example.com/a.exe"}}})"),
      "the feed has no `signature`", UpdateError);
  CHECK_THROWS_WITH_AS(
      read(R"({"version": "1.2.3", "platforms": {"windows-x86_64": {"url": "https://example.com/a.exe", "signature": "?"}}})"),
      "`signature` is not the base64 of a signature file", UpdateError);
}

} // namespace rnwebos
