#include "PackagedRoots.h"

#include <doctest/doctest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace rnwebos {

TEST_CASE("a library of its own trusts the certificates SSL_CERT_FILE names, when they can be read") {
  const auto chosen = std::filesystem::temp_directory_path() / "rn-webos-roots.pem";
  std::ofstream(chosen) << "roots";

  setenv("SSL_CERT_FILE", chosen.c_str(), 1);
  CHECK(trustedRootsFile() == chosen);

  std::filesystem::remove(chosen);
  CHECK(trustedRootsFile() != chosen);
  unsetenv("SSL_CERT_FILE");
}

TEST_CASE("a library of its own trusts the computer's certificates, else the package's") {
  const auto roots = trustedRootsFile();

  CHECK((roots.starts_with("/etc/") || roots == packagedRootsFile()));
}

} // namespace rnwebos
