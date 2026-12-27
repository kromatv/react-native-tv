# Stand-ins for the Tizen native APIs the host calls that Linux has no
# equivalent for: dlog, system_info, app_common, app, efl-extension and
# capi-media-player, which plays with libmpv where it is installed.

find_package(X11 REQUIRED)
find_package(Threads REQUIRED)
add_library(rn-tizen-simulator-shims STATIC
  src/app.c src/dlog.c src/efl_extension.c src/system_info.c
  src/player/callbacks.c src/player/codecs.c src/player/display.c src/player/events.c src/player/media.c src/player/mpv.c
  src/player/player.c src/player/settings.c)
target_include_directories(rn-tizen-simulator-shims PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_options(rn-tizen-simulator-shims PRIVATE -Wall -Wextra -Werror)
target_link_libraries(rn-tizen-simulator-shims PUBLIC
  PkgConfig::RN_TIZEN_SIMULATOR_EFL X11::X11 Threads::Threads m ${CMAKE_DL_LIBS})
