# The build for `rn-tizen simulator`: a computer standing in for a TV. The
# graphics are a TV's own, EFL's (cmake/Efl.cmake); simulator/shims stands in for
# the rest of the Tizen native API, under the target and function
# TizenNativeApi.cmake defines for a TV, so host/ builds unchanged. Linux and
# macOS build for themselves; Windows is cross-compiled (toolchain/windows.cmake).

if(NOT CMAKE_SYSTEM_NAME MATCHES "^(Linux|Darwin|Windows)$" OR (CMAKE_CROSSCOMPILING AND NOT WIN32))
  message(FATAL_ERROR "RN_TIZEN_SIMULATOR does not build for ${CMAKE_SYSTEM_NAME} here.")
endif()

if(NOT RN_TIZEN_CACHE_DIR)
  if(DEFINED ENV{RN_TIZEN_CACHE_DIR})
    set(RN_TIZEN_CACHE_DIR "$ENV{RN_TIZEN_CACHE_DIR}")
  elseif(DEFINED ENV{XDG_CACHE_HOME})
    set(RN_TIZEN_CACHE_DIR "$ENV{XDG_CACHE_HOME}/react-native-tizen")
  else()
    set(RN_TIZEN_CACHE_DIR "$ENV{HOME}/.cache/react-native-tizen")
  endif()
endif()

include("${CMAKE_CURRENT_LIST_DIR}/Efl.cmake")
if(NOT WIN32)
  find_package(CURL REQUIRED)
endif()

set(_simulator_dir "${CMAKE_CURRENT_LIST_DIR}/../../simulator")

# What an app runs on goes to one directory, which `rn-tizen simulator pack`
# archives with the licence texts beside it: the launcher and the libraries it
# finds in its own directory.
set(RN_TIZEN_SIMULATOR_OUTPUT "${CMAKE_BINARY_DIR}/app")
set(RN_TIZEN_SIMULATOR_LICENSES "${CMAKE_BINARY_DIR}/licenses")
get_target_property(_efl_file rn_tizen_efl IMPORTED_LOCATION)
cmake_path(GET _efl_file PARENT_PATH _efl_directory)
file(COPY "${_efl_file}" DESTINATION "${RN_TIZEN_SIMULATOR_OUTPUT}")
file(COPY "${_efl_directory}/licenses/" DESTINATION "${RN_TIZEN_SIMULATOR_LICENSES}")
if(APPLE)
  set(RN_TIZEN_SIMULATOR_RPATH "@loader_path")
else()
  set(RN_TIZEN_SIMULATOR_RPATH "$ORIGIN")
endif()

function(rn_tizen_simulator_binary target)
  set_target_properties(${target} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${RN_TIZEN_SIMULATOR_OUTPUT}"
    LIBRARY_OUTPUT_DIRECTORY "${RN_TIZEN_SIMULATOR_OUTPUT}"
    BUILD_WITH_INSTALL_RPATH ON
    INSTALL_RPATH "${RN_TIZEN_SIMULATOR_RPATH}")
endfunction()

add_subdirectory("${_simulator_dir}/shims" "${CMAKE_BINARY_DIR}/simulator/shims")

add_library(TizenNativeAPI INTERFACE)
target_link_libraries(TizenNativeAPI INTERFACE rn_tizen_efl CURL::libcurl rn-tizen-simulator-shims)
if(WIN32)
  target_link_libraries(TizenNativeAPI INTERFACE rn_tizen_posix)
elseif(NOT APPLE)
  # A TV build links with --no-undefined too (toolchain/tizen.cmake): a host
  # source the build misses must fail the link, not the app's start.
  string(APPEND CMAKE_SHARED_LINKER_FLAGS " -Wl,--no-undefined")
  # x86-64 has no inline atomics as wide as React Native's optional numbers.
  target_link_libraries(TizenNativeAPI INTERFACE "-Wl,--push-state,--as-needed,-latomic,--pop-state")
endif()

set(RN_TIZEN_SIMULATOR_LIBRARIES
  elementary ecore ecore_evas ecore_imf ecore_input evas eina eo efl-extension dlog curl
  capi-system-info capi-appfw-application capi-appfw-app-common capi-media-player)

function(target_link_tizen_libraries target)
  foreach(_library IN LISTS ARGN)
    if(NOT _library IN_LIST RN_TIZEN_SIMULATOR_LIBRARIES)
      message(FATAL_ERROR "lib${_library}.so has no stand-in in the simulator: add one to simulator/shims.")
    endif()
  endforeach()
  target_link_libraries(${target} PRIVATE TizenNativeAPI)
endfunction()
