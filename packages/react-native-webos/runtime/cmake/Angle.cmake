# ANGLE, the OpenGL ES driver of the simulator on a Mac, which has none: it
# draws with Metal. The two libraries are the ones Electron ships with, pinned
# by its version and SHA-256, since ANGLE itself publishes no build. They go
# beside the executable, where dyld and SDL look for them.

set(_angle_pin_file "${CMAKE_CURRENT_LIST_DIR}/../angle/dependencies.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_angle_pin_file}")
file(READ "${_angle_pin_file}" _angle_pin)
string(JSON _angle_version GET "${_angle_pin}" version)
string(JSON _angle_url GET "${_angle_pin}" url)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64)$")
  set(_angle_platform darwin-arm64)
else()
  set(_angle_platform darwin-x64)
endif()
string(JSON _angle_sha256 GET "${_angle_pin}" sha256 ${_angle_platform})
string(REPLACE "<version>" "${_angle_version}" _angle_url "${_angle_url}")
string(REPLACE "<platform>" "${_angle_platform}" _angle_url "${_angle_url}")

set(_angle_libraries libEGL.dylib libGLESv2.dylib)
set(_angle_dir "${RN_WEBOS_CACHE_DIR}/angle/${_angle_version}-${_angle_platform}")
if(NOT EXISTS "${_angle_dir}")
  message(STATUS "Downloading ANGLE from Electron ${_angle_version}")
  set(_angle_staging "${_angle_dir}.part")
  file(REMOVE_RECURSE "${_angle_staging}")
  file(DOWNLOAD "${_angle_url}" "${_angle_staging}/electron.zip" EXPECTED_HASH SHA256=${_angle_sha256} STATUS _angle_status)
  list(GET _angle_status 0 _angle_code)
  if(NOT _angle_code EQUAL 0)
    message(FATAL_ERROR "Cannot download ${_angle_url}: ${_angle_status}")
  endif()
  file(ARCHIVE_EXTRACT INPUT "${_angle_staging}/electron.zip" DESTINATION "${_angle_staging}" PATTERNS "*/libEGL.dylib" "*/libGLESv2.dylib")
  foreach(_library IN LISTS _angle_libraries)
    file(GLOB_RECURSE _angle_found "${_angle_staging}/Electron.app/*/${_library}")
    file(RENAME "${_angle_found}" "${_angle_staging}/${_library}")
    execute_process(
      COMMAND install_name_tool -id "@rpath/${_library}" "${_angle_staging}/${_library}"
      COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND codesign --force --sign - "${_angle_staging}/${_library}" COMMAND_ERROR_IS_FATAL ANY)
  endforeach()
  file(REMOVE_RECURSE "${_angle_staging}/electron.zip" "${_angle_staging}/Electron.app")
  file(RENAME "${_angle_staging}" "${_angle_dir}")
endif()

add_library(rn_webos_platform INTERFACE)
foreach(_library IN LISTS _angle_libraries)
  file(COPY "${_angle_dir}/${_library}" DESTINATION "${CMAKE_BINARY_DIR}/host")
  target_link_libraries(rn_webos_platform INTERFACE "${_angle_dir}/${_library}")
endforeach()
target_link_options(rn_webos_platform INTERFACE "LINKER:-rpath,@executable_path")
