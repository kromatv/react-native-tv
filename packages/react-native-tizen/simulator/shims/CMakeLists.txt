# Stand-ins for the Tizen native APIs the host calls: dlog, system_info,
# app_common, app, efl-extension, the window part of Elementary, and
# capi-media-player, which plays with libmpv where it is installed. The host and
# the launcher share the app's window through it, so it is a library of its own.

add_library(rn-tizen-simulator-shims SHARED
  src/app.c src/dlog.c src/efl_extension.c src/elementary.c src/screen.c src/system_info.c
  src/player/callbacks.c src/player/codecs.c src/player/display.c src/player/events.c src/player/media.c src/player/mpv.c
  src/player/plane.c src/player/player.c src/player/settings.c)
target_include_directories(rn-tizen-simulator-shims PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_options(rn-tizen-simulator-shims PRIVATE -O2 -Wall -Wextra -Werror)
target_link_libraries(rn-tizen-simulator-shims PUBLIC rn_tizen_efl)
rn_tizen_simulator_binary(rn-tizen-simulator-shims)
if(WIN32)
  target_link_libraries(rn-tizen-simulator-shims PRIVATE rn_tizen_posix)
elseif(NOT APPLE)
  target_link_libraries(rn-tizen-simulator-shims PRIVATE m)
endif()
