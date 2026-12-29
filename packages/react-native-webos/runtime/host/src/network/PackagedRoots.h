#pragma once

#include <curl/curl.h>

#include <string>

namespace rnwebos {

/// Makes a transfer verify servers against the root certificates the app's
/// package ships as `cacert.pem` in its resource directory. The runtime's TLS
/// is its own, not the TV's, so nothing else tells it which roots to trust.
/// Any thread.
void trustPackagedRoots(CURL *easy);

/// Where those certificates are, or empty when the package ships none.
std::string packagedRootsFile();

/// The certificates a library of its own should trust: those `SSL_CERT_FILE`
/// names, else the computer's, else the package's. Empty when there are none.
std::string trustedRootsFile();

} // namespace rnwebos
