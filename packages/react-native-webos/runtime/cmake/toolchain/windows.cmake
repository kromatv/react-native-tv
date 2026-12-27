# Cross-compiles the simulator's runtime for Windows with llvm-mingw: clang,
# lld, libc++ and the mingw-w64 headers, linked against Windows' own C runtime.
#
#   -DCMAKE_TOOLCHAIN_FILE=<this file>
#   -DLLVM_MINGW_DIR=<dir>             the extracted llvm-mingw
#   -DCMAKE_SYSTEM_PROCESSOR=aarch64   for Windows on ARM; default: x86_64

set(CMAKE_SYSTEM_NAME Windows)
if(NOT CMAKE_SYSTEM_PROCESSOR)
  set(CMAKE_SYSTEM_PROCESSOR x86_64)
endif()
set(LLVM_MINGW_DIR "${LLVM_MINGW_DIR}" CACHE PATH "The extracted llvm-mingw toolchain")
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES LLVM_MINGW_DIR CMAKE_SYSTEM_PROCESSOR)

set(_windows_triple "${CMAKE_SYSTEM_PROCESSOR}-w64-mingw32")
set(_windows_tools "${LLVM_MINGW_DIR}/bin/${_windows_triple}")
set(CMAKE_C_COMPILER "${_windows_tools}-clang")
set(CMAKE_CXX_COMPILER "${_windows_tools}-clang++")
set(CMAKE_ASM_COMPILER "${_windows_tools}-clang")
set(CMAKE_RC_COMPILER "${_windows_tools}-windres")
set(CMAKE_AR "${LLVM_MINGW_DIR}/bin/llvm-ar" CACHE FILEPATH "" FORCE)
set(CMAKE_RANLIB "${LLVM_MINGW_DIR}/bin/llvm-ranlib" CACHE FILEPATH "" FORCE)
set(CMAKE_STRIP "${LLVM_MINGW_DIR}/bin/llvm-strip" CACHE FILEPATH "" FORCE)

set(CMAKE_FIND_ROOT_PATH "${LLVM_MINGW_DIR}/${_windows_triple}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Windows 10 1809: the first with AF_UNIX sockets and the calls folly and SDL make.
set(_windows_definitions
  "-D_WIN32_WINNT=0x0A00 -DNOMINMAX -DWIN32_LEAN_AND_MEAN -D_USE_MATH_DEFINES -D_CRT_NONSTDC_NO_WARNINGS -D_POSIX_THREAD_SAFE_FUNCTIONS=200112L")
get_filename_component(RN_WEBOS_WINDOWS_DIR "${CMAKE_CURRENT_LIST_DIR}/../../windows" ABSOLUTE)
set(CMAKE_C_FLAGS_INIT "${_windows_definitions}")
set(CMAKE_CXX_FLAGS_INIT "${_windows_definitions}")
# One file to hand over: libc++, libunwind and winpthreads go in it.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")

# Skia compiles itself with GN, outside CMake, as it does for Linux: its rules
# for Windows want Visual Studio.
set(RN_WEBOS_SKIA_CFLAGS
  -D_WIN32_WINNT=0x0A00 -DNOMINMAX -DWIN32_LEAN_AND_MEAN -D_USE_MATH_DEFINES
  -DSK_BUILD_FOR_UNIX "-I${RN_WEBOS_WINDOWS_DIR}/include" -include posix.h)
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
  set(_windows_skia_cpu arm64)
else()
  set(_windows_skia_cpu x64)
endif()
set(RN_WEBOS_SKIA_TARGET_ARGS
  "target_cpu = \"${_windows_skia_cpu}\""
  "cc = \"${CMAKE_C_COMPILER}\""
  "cxx = \"${CMAKE_CXX_COMPILER}\""
  "ar = \"${LLVM_MINGW_DIR}/bin/llvm-ar\"")
