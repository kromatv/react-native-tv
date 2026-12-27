# What the simulator's runtime needs on Windows and finds in the system
# elsewhere: zlib, for libcurl, and the POSIX calls of windows/.

set(_windows_pins_file "${CMAKE_CURRENT_LIST_DIR}/../windows/dependencies.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_windows_pins_file}")
file(READ "${_windows_pins_file}" _windows_pins)
string(JSON _zlib_url GET "${_windows_pins}" zlib url)
string(JSON _zlib_sha256 GET "${_windows_pins}" zlib sha256)
FetchContent_Declare(zlib
  URL "${_zlib_url}"
  URL_HASH SHA256=${_zlib_sha256}
  DOWNLOAD_DIR "${RN_WEBOS_DOWNLOAD_DIR}/zlib"
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  SOURCE_SUBDIR "rn-webos-no-cmakelists")
FetchContent_MakeAvailable(zlib)

add_library(rn_webos_zlib STATIC
  "${zlib_SOURCE_DIR}/adler32.c" "${zlib_SOURCE_DIR}/crc32.c" "${zlib_SOURCE_DIR}/inffast.c"
  "${zlib_SOURCE_DIR}/inflate.c" "${zlib_SOURCE_DIR}/inftrees.c" "${zlib_SOURCE_DIR}/zutil.c")
target_include_directories(rn_webos_zlib SYSTEM PUBLIC "${zlib_SOURCE_DIR}")
add_library(ZLIB::ZLIB ALIAS rn_webos_zlib)
set(ZLIB_INCLUDE_DIR "${zlib_SOURCE_DIR}" CACHE PATH "" FORCE)
set(ZLIB_LIBRARY rn_webos_zlib CACHE STRING "" FORCE)

file(GLOB _posix_sources CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_LIST_DIR}/../windows/*.c" "${CMAKE_CURRENT_LIST_DIR}/../windows/*.cpp")
add_library(rn_webos_posix STATIC ${_posix_sources})
target_include_directories(rn_webos_posix SYSTEM PUBLIC "${CMAKE_CURRENT_LIST_DIR}/../windows/include")
target_link_libraries(rn_webos_posix PUBLIC ws2_32)
target_link_libraries(rn_webos_platform INTERFACE rn_webos_posix)
