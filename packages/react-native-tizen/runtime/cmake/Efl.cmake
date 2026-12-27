# The Enlightenment libraries the simulator draws with, the ones a Samsung TV's
# apps draw with: Evas and the Ecore under it, built from their source with
# what they need, as one library. efl/efl.patch leaves out the rest of EFL
# (Elementary, Edje, X11), and efl/options.ini has the build's options. Meson
# builds it once, into RN_TIZEN_CACHE_DIR.

set(_efl_dir "${CMAKE_CURRENT_LIST_DIR}/../efl")
file(GLOB _efl_wraps CONFIGURE_DEPENDS "${_efl_dir}/subprojects/*.wrap")
set(_efl_inputs "${CMAKE_CURRENT_LIST_FILE}" "${_efl_dir}/dependencies.json" "${_efl_dir}/efl.patch"
  "${_efl_dir}/options.ini" ${_efl_wraps})
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_efl_inputs})
set(_efl_digests "")
foreach(_input IN LISTS _efl_inputs)
  file(SHA256 "${_input}" _digest)
  string(APPEND _efl_digests "${_digest}")
endforeach()
string(SHA256 _efl_key "${_efl_digests}")
string(SUBSTRING "${_efl_key}" 0 12 _efl_key)

file(READ "${_efl_dir}/dependencies.json" _efl_dependencies)
string(JSON _efl_version GET "${_efl_dependencies}" efl version)
set(_efl_cache "${RN_TIZEN_CACHE_DIR}/efl")
set(_efl_prefix "${_efl_cache}/${_efl_version}-${_efl_key}")
if(APPLE)
  set(_efl_library libefl-one.1.dylib)
else()
  set(_efl_library libefl-one.so.1)
endif()

# Downloads the dependency `name`, and unpacks it in ${_efl_cache}/source.
function(_efl_unpack name)
  string(JSON url GET "${_efl_dependencies}" ${name} url)
  string(JSON sha256 GET "${_efl_dependencies}" ${name} sha256)
  set(archive "${_efl_cache}/${name}.tar.gz")
  file(DOWNLOAD "${url}" "${archive}" EXPECTED_HASH SHA256=${sha256})
  file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${_efl_cache}/source" ${ARGN})
  file(REMOVE "${archive}")
endfunction()

# The licence texts of EFL and of each library it carries, for who hands the build on.
function(_efl_collect_licenses source destination)
  file(COPY "${source}/licenses" "${source}/COPYING" DESTINATION "${destination}/efl")
  file(GLOB texts "${source}/subprojects/*/COPYING" "${source}/subprojects/*/COPYRIGHT"
    "${source}/subprojects/*/LICENSE" "${source}/subprojects/*/LICENSE.md" "${source}/subprojects/*/LICENSE.TXT"
    "${source}/subprojects/freetype*/docs/FTL.TXT")
  list(FILTER texts EXCLUDE REGEX "/gperf/")
  foreach(text IN LISTS texts)
    file(RELATIVE_PATH name "${source}/subprojects" "${text}")
    string(REGEX MATCH "^[^/]+" library "${name}")
    file(COPY "${text}" DESTINATION "${destination}/${library}")
  endforeach()
endfunction()

function(_efl_build)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(source "${_efl_cache}/source/efl-${_efl_version}")
  set(build "${_efl_cache}/build")
  set(installed "${_efl_prefix}.part")
  message(STATUS "Building EFL ${_efl_version}, once on this computer")
  file(REMOVE_RECURSE "${_efl_cache}/source" "${build}" "${installed}")
  _efl_unpack(efl PATTERNS "*/meson*" "*/src/*" "*/po/*" "*/header_checks/*" "*/*.in" "*/COPYING"
    "*/licenses/*")
  _efl_unpack(meson)
  file(COPY "${_efl_dir}/subprojects" DESTINATION "${source}")
  string(JSON meson_version GET "${_efl_dependencies}" meson version)
  set(meson "${Python3_EXECUTABLE}" "${_efl_cache}/source/meson-${meson_version}/meson.py")
  set(with_tools "${CMAKE_COMMAND}" -E env "CC=${CMAKE_C_COMPILER}" "CXX=${CMAKE_CXX_COMPILER}"
    "NINJA=${CMAKE_MAKE_PROGRAM}" "MACOSX_DEPLOYMENT_TARGET=${CMAKE_OSX_DEPLOYMENT_TARGET}")
  foreach(step IN ITEMS
      "patch;-p1;-i;${_efl_dir}/efl.patch"
      "${with_tools};${meson};setup;${build};${source};--native-file;${_efl_dir}/options.ini;--prefix;${installed}"
      "${with_tools};${CMAKE_MAKE_PROGRAM};-C;${build};install")
    execute_process(COMMAND ${step} WORKING_DIRECTORY "${source}" OUTPUT_FILE "${_efl_cache}/build.log"
      ERROR_FILE "${_efl_cache}/build.log" RESULT_VARIABLE code)
    if(NOT code EQUAL 0)
      message(FATAL_ERROR "EFL ${_efl_version} did not build. Its log: ${_efl_cache}/build.log")
    endif()
  endforeach()
  file(REAL_PATH "${installed}/lib/${_efl_library}" library)
  file(RENAME "${library}" "${installed}/${_efl_library}")
  _efl_collect_licenses("${source}" "${installed}/licenses")
  file(REMOVE_RECURSE "${_efl_cache}/source" "${build}" "${installed}/lib" "${installed}/bin" "${installed}/share"
    "${installed}/etc" "${installed}/var")
  if(APPLE)
    execute_process(COMMAND install_name_tool -id "@rpath/${_efl_library}" "${installed}/${_efl_library}"
      COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND codesign --force --sign - "${installed}/${_efl_library}" COMMAND_ERROR_IS_FATAL ANY)
  endif()
  file(RENAME "${installed}" "${_efl_prefix}")
endfunction()

if(NOT EXISTS "${_efl_prefix}")
  _efl_build()
endif()

add_library(rn_tizen_efl SHARED IMPORTED GLOBAL)
set_target_properties(rn_tizen_efl PROPERTIES IMPORTED_LOCATION "${_efl_prefix}/${_efl_library}")
foreach(_directory IN ITEMS
    eina-1 eina-1/eina eo-1 efl-1 efl-1/interfaces emile-1 eet-1 ecore-1 ecore-input-1 evas-1 evas-1/canvas
    evas-1/gesture ecore-input-evas-1 ecore-evas-1 ecore-imf-1)
  target_include_directories(rn_tizen_efl SYSTEM INTERFACE "${_efl_prefix}/include/${_directory}")
endforeach()
target_link_libraries(rn_tizen_efl INTERFACE Threads::Threads ${CMAKE_DL_LIBS})
