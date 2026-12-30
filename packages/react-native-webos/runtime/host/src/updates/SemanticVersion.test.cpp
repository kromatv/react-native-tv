#include "SemanticVersion.h"

#include <doctest/doctest.h>

namespace rnwebos {

namespace {

SemanticVersion version(std::string_view text) {
  const auto parsed = SemanticVersion::parse(text);
  REQUIRE_MESSAGE(parsed.has_value(), text);
  return *parsed;
}

} // namespace

TEST_CASE("SemanticVersion puts versions in the order semver.org gives as its example") {
  constexpr std::array ordered{"1.0.0-alpha", "1.0.0-alpha.1", "1.0.0-alpha.beta", "1.0.0-beta", "1.0.0-beta.2",
      "1.0.0-beta.11", "1.0.0-rc.1", "1.0.0", "1.0.1", "1.10.0", "2.0.0"};

  for (std::size_t index = 1; index < ordered.size(); ++index) {
    CAPTURE(ordered[index]);
    CHECK(version(ordered[index - 1]) < version(ordered[index]));
    CHECK(version(ordered[index]) > version(ordered[index - 1]));
  }
}

TEST_CASE("SemanticVersion reads the number of a build after a hyphen as a number") {
  CHECK(version("0.1.41-999999") < version("0.1.41-3678215"));
  CHECK(version("0.1.41-3678215") < version("0.1.41"));
}

TEST_CASE("SemanticVersion leaves build metadata out") {
  CHECK(version("1.2.3+linux.5") == version("1.2.3"));
  CHECK(version("1.2.3-beta.4+x").text() == "1.2.3-beta.4");
}

TEST_CASE("SemanticVersion refuses what is not a version") {
  for (const auto *text : {"", "1", "1.2", "1.2.3.4", "v1.2.3", "1.2.x", "1.2.3-", "1.2.3-a..b", "1.2.3-a/b", "1.2.3-..",
           " 1.2.3", "1.2.-3", "99999999999999999999.0.0"}) {
    CAPTURE(text);
    CHECK_FALSE(SemanticVersion::parse(text).has_value());
  }
}

} // namespace rnwebos
