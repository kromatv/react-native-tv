# react-native-webos: Hermes, React Native's C++ core and the webOS host, linked
# into the one executable an app's package starts.

file(GLOB_RECURSE _host_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(FILTER _host_sources EXCLUDE REGEX "\\.test\\.cpp$")
if(TARGET expo_modules_common)
  file(GLOB_RECURSE _expo_host_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/expo/*.cpp")
  list(FILTER _expo_host_sources EXCLUDE REGEX "\\.test\\.cpp$")
  list(APPEND _host_sources ${_expo_host_sources})
endif()
if(RN_WEBOS_DEVELOPMENT)
  file(GLOB_RECURSE _devsupport_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/devsupport/*.cpp")
  list(FILTER _devsupport_sources EXCLUDE REGEX "\\.test\\.cpp$")
  list(APPEND _host_sources ${_devsupport_sources})
endif()
list(FILTER _host_sources EXCLUDE REGEX "/src/main\\.cpp$")
# An app for a computer has code of its own. The tests of a simulator on Linux cover what needs no window.
if(NOT RN_WEBOS_COMPUTER)
  list(FILTER _host_sources EXCLUDE REGEX
    "/(platform/(SimulatorPad|ComputerStart(Mac|Windows)?)|modules/video/(MpvGlFrames|Gl(Textures|Worker(Windows)?)|PictureInPicture|SharedGlContext))\\.cpp$")
  if(NOT RN_WEBOS_TESTS OR NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(_computer_only "/(updates/[A-Za-z]+|installer/[A-Za-z]+|input/(ComputerKeys|GamepadInput)|logging/LogFile|platform/(AppBundleMac|BareWindow(Mac|Windows)?|Computer(Session|Mac|Windows)?|DBus[A-Za-z]+|DesktopWindow|EmulatedInput|GameModeAwake|IdleCursor|MediaKeyOnce|Mpris|NowPlaying[A-Za-z]+|Picture[A-Za-z]+|SuspendWatch|TitleBar(Mac|Windows)?|WindowPlace))(\\.test)?\\.cpp$")
    list(FILTER _host_sources EXCLUDE REGEX "${_computer_only}")
  endif()
elseif(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # Game Mode is SteamOS's, and D-Bus a Linux desktop's.
  list(FILTER _host_sources EXCLUDE REGEX "/platform/(EmulatedInput|GameModeAwake|DBus[A-Za-z]+|Mpris)\\.cpp$")
endif()
if(RN_WEBOS_COMPUTER AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # A Linux app's own script updates it (runtime/linux/app/AppRun).
  list(FILTER _host_sources EXCLUDE REGEX "/updates/[A-Za-z]+\\.cpp$")
endif()
if(NOT RN_WEBOS_SIMULATOR)
  list(FILTER _host_sources EXCLUDE REGEX
    "/(platform/(OffscreenGl|Simulator[A-Za-z]*|ThreadHold[A-Za-z]*|TvSpeed)|modules/video/Mpv[A-Za-z]*)\\.cpp$")
endif()
# <Name>Windows.cpp is <Name>.cpp on Windows, and <Name>Mac.cpp is it on a Mac.
foreach(_system Windows Mac)
  set(_system_sources ${_host_sources})
  list(FILTER _system_sources INCLUDE REGEX "${_system}\\.cpp$")
  if((WIN32 AND _system STREQUAL "Windows") OR (APPLE AND _system STREQUAL "Mac"))
    list(TRANSFORM _system_sources REPLACE "${_system}\\.cpp$" ".cpp")
  endif()
  list(REMOVE_ITEM _host_sources ${_system_sources})
endforeach()
if(WIN32)
  # Windows' access refuses X_OK; mingw-w64's own passes over it.
  set_source_files_properties(src/platform/AppPaths.cpp PROPERTIES COMPILE_DEFINITIONS __USE_MINGW_ACCESS)
elseif(APPLE)
  # The frameworks here with no C interface.
  set_source_files_properties(
    src/input/WheelTravelMac.cpp
    src/installer/InstallerStepsMac.cpp src/platform/BareWindowMac.cpp src/platform/NowPlayingPanelMac.cpp
    src/platform/PictureSpacesMac.cpp src/platform/TitleBarMac.cpp PROPERTIES
    COMPILE_OPTIONS "-x;objective-c++;-fobjc-arc")
endif()
# React Native's cross-platform TextInput props. Its Android props, shadow node
# and state need Android's serializable props or Java, so host/src/fabric has
# its own.
set(_textinput_dir "${REACT_COMMON_DIR}/react/renderer/components/textinput")
set(_textinput_sources "${_textinput_dir}/BaseTextInputProps.cpp")
set_source_files_properties(${_textinput_sources} PROPERTIES COMPILE_OPTIONS "-include;cstdint")
list(APPEND _host_sources ${_textinput_sources})

set(_react_native_roots
  bridgeless bridgelesshermes bridgelessnativeviewconfig
  react_renderer_scheduler react_renderer_uimanager react_renderer_mounting react_renderer_componentregistry
  rrc_root rrc_view rrc_text rrc_image rrc_scrollview rrc_modal rrc_native react_codegen_rncore
  react_renderer_textlayoutmanager react_nativemodule_core react_nativemodule_defaults
  jsi jsireact jsitooling hermesvm_a folly_runtime glog)

# The host's objects, which the executable links as they are and the tests in
# src/**/*.test.cpp link from an archive, so a test pulls in only what it uses.
add_library(rn_webos_host OBJECT ${_host_sources})
target_include_directories(rn_webos_host PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_reactnative_options(rn_webos_host PRIVATE)
target_compile_options(rn_webos_host PRIVATE -Wno-error)
if(TARGET expo_modules_common)
  list(APPEND _react_native_roots expo_modules_common)
  target_compile_definitions(rn_webos_host PRIVATE RN_WEBOS_EXPO=1)
endif()
if(RN_WEBOS_DEVELOPMENT)
  target_compile_definitions(rn_webos_host PRIVATE RN_WEBOS_DEV_SUPPORT=1)
endif()
if(RN_WEBOS_SIMULATOR)
  target_compile_definitions(rn_webos_host PUBLIC RN_WEBOS_SIMULATOR=1)
endif()
if(RN_WEBOS_COMPUTER)
  target_compile_definitions(rn_webos_host PUBLIC RN_WEBOS_COMPUTER=1)
endif()
if((RN_WEBOS_COMPUTER OR RN_WEBOS_TESTS) AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # Its headers only: src/platform/DBusLibrary.cpp opens the desktop's own.
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(rn_webos_dbus REQUIRED dbus-1)
  target_include_directories(rn_webos_host SYSTEM PUBLIC ${rn_webos_dbus_INCLUDE_DIRS})
endif()
target_link_libraries(rn_webos_host PUBLIC
  ${_react_native_roots} rn_webos_skia SDL3::SDL3-static CURL::libcurl rn_webos_platform Threads::Threads
  ${CMAKE_DL_LIBS})

if(TARGET rn_webos_monocypher)
  target_link_libraries(rn_webos_host PUBLIC rn_webos_monocypher)
endif()

add_executable(react-native-webos src/main.cpp)
if(WIN32)
  target_sources(react-native-webos PRIVATE ../windows/runtime.rc)
  if(RN_WEBOS_APP_RESOURCES)
    target_sources(react-native-webos PRIVATE "${RN_WEBOS_APP_RESOURCES}")
    get_filename_component(_app_resources_dir "${RN_WEBOS_APP_RESOURCES}" DIRECTORY)
    set_source_files_properties("${RN_WEBOS_APP_RESOURCES}" PROPERTIES OBJECT_DEPENDS "${_app_resources_dir}/app.ico")
  endif()
endif()
target_compile_reactnative_options(react-native-webos PRIVATE)
target_compile_options(react-native-webos PRIVATE -Wno-error)
target_link_libraries(react-native-webos PRIVATE rn_webos_host)
rn_webos_link_object_closure(react-native-webos ${_react_native_roots})
target_link_options(react-native-webos PRIVATE ${RN_WEBOS_DROP_UNUSED_CODE})
if(NOT RN_WEBOS_SIMULATOR)
  rn_webos_check_tv_libraries(react-native-webos)
endif()
if(RN_WEBOS_COMPUTER AND APPLE)
  target_link_libraries(react-native-webos PRIVATE
    "-framework AppKit" "-framework CoreFoundation" "-framework IOKit" "-framework MediaPlayer"
    "-framework SystemConfiguration")
elseif(RN_WEBOS_COMPUTER AND WIN32)
  # Without it Windows opens a console beside the window.
  set_target_properties(react-native-webos PROPERTIES WIN32_EXECUTABLE ON)
  target_link_libraries(react-native-webos PRIVATE dwmapi ole32 runtimeobject shcore shell32)
elseif(RN_WEBOS_COMPUTER)
  target_link_libraries(react-native-webos PRIVATE rn_webos_older_glibc)
  target_link_options(react-native-webos PRIVATE -static-libstdc++ -static-libgcc)
  set_target_properties(react-native-webos PROPERTIES BUILD_RPATH "$ORIGIN/../lib")
endif()

if(RN_WEBOS_TESTS)
  file(GLOB_RECURSE _host_test_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.test.cpp")
  if(TARGET expo_modules_common)
    file(GLOB_RECURSE _expo_test_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/expo/*.test.cpp")
    list(APPEND _host_test_sources ${_expo_test_sources})
  endif()
  if(RN_WEBOS_DEVELOPMENT)
    file(GLOB_RECURSE _devsupport_test_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/devsupport/*.test.cpp")
    list(APPEND _host_test_sources ${_devsupport_test_sources})
  endif()
  if(DEFINED _computer_only)
    list(FILTER _host_test_sources EXCLUDE REGEX "${_computer_only}")
  endif()
  if(NOT TARGET rn_webos_older_glibc)
    list(FILTER _host_test_sources EXCLUDE REGEX "/OlderGlibc\\.test\\.cpp$")
  endif()
  rn_webos_add_host_tests(rn-webos-host-tests
    SOURCES ${_host_test_sources}
    HOST rn_webos_host
    ROOTS ${_react_native_roots}
    INSTRUMENT react_renderer_textlayoutmanager hermesPlatformIntl_obj)
  if(TARGET rn_webos_older_glibc)
    target_link_libraries(rn-webos-host-tests PRIVATE rn_webos_older_glibc)
  endif()
  if(TARGET expo_modules_common)
    # An Expo module registers itself from a static initializer in its own file
    # (RN_WEBOS_EXPO_MODULE), which never runs from an archive member no test
    # references: link the Expo host's objects whole, as the executable does.
    target_sources(rn-webos-host-tests PRIVATE "$<FILTER:$<TARGET_OBJECTS:rn_webos_host>,INCLUDE,/expo/>")
  endif()
  # A component descriptor registers itself from a static initializer too
  # (RN_WEBOS_COMPONENT_DESCRIPTOR): link the core's, so the registry a test
  # builds has them.
  target_sources(rn-webos-host-tests PRIVATE
    "$<FILTER:$<TARGET_OBJECTS:rn_webos_host>,INCLUDE,/fabric/[A-Za-z]+ComponentDescriptors?\\.cpp\\.o>")
  # react-native-svg's views compile only for an app that uses the package
  # (cmake/Libraries.cmake); the nodes they feed, which do the drawing, need
  # no package.
  file(GLOB _svg_node_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/svg/*.cpp")
  list(FILTER _svg_node_sources EXCLUDE REGEX "(Views?|ComponentDescriptors|\\.test)\\.cpp$")
  target_sources(rn-webos-host-tests PRIVATE ${_svg_node_sources})
  if(RN_WEBOS_COVERAGE)
    set_source_files_properties(${_svg_node_sources} PROPERTIES
      COMPILE_OPTIONS "-fprofile-instr-generate;-fcoverage-mapping")
  endif()
  # The full ICU data file ICU's sources ship, for the host's ICU setup to load
  # and for every test that lays out text (src/text/TextEngineData.test.cpp).
  target_compile_definitions(rn-webos-host-tests PRIVATE
    "RN_WEBOS_TEST_ICU_DATA_DIR=\"${icu_SOURCE_DIR}/source/data/in\"")
  # Skia's own test fonts, a static and a variable one.
  set_source_files_properties(src/text/VariableFont.test.cpp expo/modules/ExpoFontLoaderModule.test.cpp PROPERTIES
    COMPILE_DEFINITIONS "RN_WEBOS_TEST_FONT_DIR=\"${RN_WEBOS_SKIA_SOURCE_DIR}/resources/fonts\"")
endif()
