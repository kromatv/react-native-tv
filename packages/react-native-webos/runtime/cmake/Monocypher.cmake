# Checks the signature of an update (host/src/updates/Minisign.cpp): Ed25519 and
# BLAKE2b, which Mbed TLS has neither of.

include("${CMAKE_CURRENT_LIST_DIR}/WindowsPin.cmake")
rn_webos_fetch_windows_pin(monocypher)

add_library(rn_webos_monocypher STATIC
  "${monocypher_SOURCE_DIR}/src/monocypher.c"
  "${monocypher_SOURCE_DIR}/src/optional/monocypher-ed25519.c")
target_include_directories(rn_webos_monocypher SYSTEM PUBLIC
  "${monocypher_SOURCE_DIR}/src" "${monocypher_SOURCE_DIR}/src/optional")
