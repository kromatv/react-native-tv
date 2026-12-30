# The build for `rn-webos simulator`: a computer standing in for a TV. What a TV's
# sysroot provides comes from it: OpenGL ES, Mesa's on Linux and ANGLE's on a
# Mac. Skia, SDL, libcurl and Mbed TLS are built from the same sources as for
# a TV.

if(NOT CMAKE_SYSTEM_NAME MATCHES "^(Linux|Darwin|Windows)$")
  message(FATAL_ERROR "RN_WEBOS_SIMULATOR builds for Linux, macOS and Windows, not for ${CMAKE_SYSTEM_NAME}.")
endif()

if(APPLE OR WIN32)
  include("${CMAKE_CURRENT_LIST_DIR}/Angle.cmake")
  return()
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(RN_WEBOS_SIMULATOR_GLES REQUIRED IMPORTED_TARGET egl glesv2)

add_library(rn_webos_platform INTERFACE)
# x86-64 has no inline atomics as wide as React Native's optional numbers. An
# app for a Linux computer carries them, and its C++ library, as a TV's does.
set(_atomic "-Wl,--push-state,--as-needed,-latomic,--pop-state")
if(RN_WEBOS_COMPUTER)
  set(_atomic "-l:libatomic.a")
endif()
target_link_libraries(rn_webos_platform INTERFACE PkgConfig::RN_WEBOS_SIMULATOR_GLES "${_atomic}")

if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64" AND (RN_WEBOS_COMPUTER OR RN_WEBOS_TESTS))
  add_library(rn_webos_older_glibc OBJECT "${CMAKE_CURRENT_LIST_DIR}/../linux/older_glibc.c")
  target_compile_options(rn_webos_older_glibc PRIVATE -O2 -Wall -Wextra -Werror -ffunction-sections)
endif()
