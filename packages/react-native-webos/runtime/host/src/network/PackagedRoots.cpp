#include "PackagedRoots.h"

#include "../platform/AppPaths.h"

#include <unistd.h>

#include <array>
#include <cstdlib>

namespace rnwebos {

std::string packagedRootsFile() {
  auto bundle = appPaths().resource + "cacert.pem";
  return access(bundle.c_str(), R_OK) == 0 ? bundle : std::string();
}

std::string trustedRootsFile() {
  if (const char *chosen = std::getenv("SSL_CERT_FILE"); chosen != nullptr && access(chosen, R_OK) == 0) return chosen;
  constexpr std::array kComputerRoots{"/etc/ssl/certs/ca-certificates.crt", "/etc/pki/tls/certs/ca-bundle.crt"};
  for (const auto *roots : kComputerRoots) {
    if (access(roots, R_OK) == 0) return roots;
  }
  return packagedRootsFile();
}

void trustPackagedRoots(CURL *easy) {
#if RN_WEBOS_COMPUTER
  static const auto bundle = trustedRootsFile();
  if (bundle.empty()) return;
#elif RN_WEBOS_SIMULATOR
  // The simulator's libcurl is built with a default bundle, for an app staged without one.
  static const auto bundle = packagedRootsFile();
  if (bundle.empty()) return;
#else
  static const std::string bundle = appPaths().resource + "cacert.pem";
#endif
  curl_easy_setopt(easy, CURLOPT_CAINFO, bundle.c_str());
}

} // namespace rnwebos
