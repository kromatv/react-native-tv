# The simulator's stand-in for the TV's .NET shell (shell/): starts the host in
# an Ecore main loop, runs the commands of its control channel, and shows the TV's
# screen in a window of this computer, which SDL opens.

FetchContent_Declare(sdl
  URL "https://github.com/libsdl-org/SDL/releases/download/release-3.4.14/SDL3-3.4.14.tar.gz"
  URL_HASH SHA256=30d4aa2b3037718142b32dffd4e72f917ebb6cc5227150e7bb9c45efb2153aeb
  DOWNLOAD_DIR "${RN_TIZEN_DOWNLOAD_DIR}/sdl"
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  EXCLUDE_FROM_ALL)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
foreach(_subsystem AUDIO GPU CAMERA JOYSTICK HAPTIC HIDAPI POWER SENSOR DIALOG)
  set(SDL_${_subsystem} OFF CACHE BOOL "" FORCE)
endforeach()
foreach(_feature OPENGL OPENGLES VULKAN KMSDRM OFFSCREEN WAYLAND DBUS IBUS LIBUDEV)
  set(SDL_${_feature} OFF CACHE BOOL "" FORCE)
endforeach()
FetchContent_MakeAvailable(sdl)
file(COPY "${sdl_SOURCE_DIR}/LICENSE.txt" DESTINATION "${RN_TIZEN_SIMULATOR_LICENSES}/SDL")

add_executable(rn-tizen-simulator
  main.cpp Control.cpp ControlChannel.cpp ControlChannelWindows.cpp KeyboardRemote.cpp LineSplitter.cpp
  RemoteKeys.cpp ScreenWindow.cpp Screenshot.cpp ThreadHoldLinux.cpp ThreadHoldMac.cpp ThreadHoldWindows.cpp
  TvSpeed.cpp)
if(WIN32)
  target_sources(rn-tizen-simulator PRIVATE ../../runtime/windows/runtime.rc)
endif()
target_link_libraries(rn-tizen-simulator PRIVATE react-native-tizen TizenNativeAPI SDL3::SDL3-static Threads::Threads)
target_compile_options(rn-tizen-simulator PRIVATE -Wall -Wextra -Werror)
rn_tizen_simulator_binary(rn-tizen-simulator)
