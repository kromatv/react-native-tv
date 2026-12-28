# What the simulator's runtime needs on Windows and finds in the system
# elsewhere: libcurl, over Windows' own TLS, zlib, for libcurl, and the POSIX
# calls of windows/.

set(_windows_pins_file "${CMAKE_CURRENT_LIST_DIR}/../windows/dependencies.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_windows_pins_file}")
file(READ "${_windows_pins_file}" _windows_pins)
foreach(_name IN ITEMS zlib curl)
  string(JSON _url GET "${_windows_pins}" ${_name} url)
  string(JSON _sha256 GET "${_windows_pins}" ${_name} sha256)
  FetchContent_Declare(${_name}
    URL "${_url}"
    URL_HASH SHA256=${_sha256}
    DOWNLOAD_DIR "${RN_TIZEN_DOWNLOAD_DIR}/${_name}"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR "rn-tizen-no-cmakelists")
endforeach()
FetchContent_MakeAvailable(zlib curl)

add_library(rn_tizen_zlib STATIC
  "${zlib_SOURCE_DIR}/adler32.c" "${zlib_SOURCE_DIR}/crc32.c" "${zlib_SOURCE_DIR}/inffast.c"
  "${zlib_SOURCE_DIR}/inflate.c" "${zlib_SOURCE_DIR}/inftrees.c" "${zlib_SOURCE_DIR}/zutil.c")
target_include_directories(rn_tizen_zlib SYSTEM PUBLIC "${zlib_SOURCE_DIR}")
add_library(ZLIB::ZLIB ALIAS rn_tizen_zlib)
set(ZLIB_INCLUDE_DIR "${zlib_SOURCE_DIR}" CACHE PATH "" FORCE)
set(ZLIB_LIBRARY rn_tizen_zlib CACHE STRING "" FORCE)

set(CURL_ENABLE_SSL ON CACHE BOOL "" FORCE)
set(CURL_USE_SCHANNEL ON CACHE BOOL "" FORCE)
set(CURL_ZLIB ON CACHE STRING "" FORCE)
set(HTTP_ONLY ON CACHE BOOL "" FORCE)
set(BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
foreach(_option BUILD_CURL_EXE BUILD_SHARED_LIBS BUILD_TESTING BUILD_EXAMPLES BUILD_LIBCURL_DOCS BUILD_MISC_DOCS
    ENABLE_CURL_MANUAL CURL_ENABLE_EXPORT_TARGET PICKY_COMPILER CURL_USE_PKGCONFIG CURL_USE_CMAKECONFIG USE_NGHTTP2
    USE_LIBIDN2 CURL_USE_LIBPSL CURL_USE_LIBSSH2)
  set(${_option} OFF CACHE BOOL "" FORCE)
endforeach()
set(CURL_BROTLI OFF CACHE STRING "" FORCE)
set(CURL_ZSTD OFF CACHE STRING "" FORCE)
set(CURL_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
add_subdirectory("${curl_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/curl" EXCLUDE_FROM_ALL)
target_compile_options(libcurl_static PRIVATE -Os -w)
file(COPY "${curl_SOURCE_DIR}/COPYING" DESTINATION "${RN_TIZEN_SIMULATOR_LICENSES}/curl")
file(COPY "${zlib_SOURCE_DIR}/LICENSE" DESTINATION "${RN_TIZEN_SIMULATOR_LICENSES}/zlib")

file(GLOB _posix_sources CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_LIST_DIR}/../windows/*.c" "${CMAKE_CURRENT_LIST_DIR}/../windows/*.cpp")
add_library(rn_tizen_posix STATIC ${_posix_sources})
target_include_directories(rn_tizen_posix SYSTEM PUBLIC "${CMAKE_CURRENT_LIST_DIR}/../windows/include")
target_link_libraries(rn_tizen_posix PUBLIC ws2_32)
