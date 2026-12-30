# Fetches what windows/dependencies.json pins under `name`, as <name>_SOURCE_DIR.

include(FetchContent)

function(rn_webos_fetch_windows_pin name)
  set(_pins_file "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../windows/dependencies.json")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_pins_file}")
  file(READ "${_pins_file}" _pins)
  string(JSON _url GET "${_pins}" ${name} url)
  string(JSON _sha256 GET "${_pins}" ${name} sha256)
  FetchContent_Declare(${name}
    URL "${_url}"
    URL_HASH SHA256=${_sha256}
    DOWNLOAD_DIR "${RN_WEBOS_DOWNLOAD_DIR}/${name}"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR "rn-webos-no-cmakelists")
  FetchContent_MakeAvailable(${name})
  set(${name}_SOURCE_DIR "${${name}_SOURCE_DIR}" PARENT_SCOPE)
endfunction()
