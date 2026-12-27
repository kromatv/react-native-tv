# The simulator's stand-in for the TV's compositor: it shows the app's window
# fullscreen and focused, and blends it over the video plane.

find_package(X11 REQUIRED COMPONENTS Xcomposite Xdamage Xfixes Xrender)

add_executable(rn-tizen-simulator-compositor main.c scene.c windows.c)
target_link_libraries(rn-tizen-simulator-compositor PRIVATE
  X11::X11 X11::Xcomposite X11::Xdamage X11::Xfixes X11::Xrender)
target_compile_options(rn-tizen-simulator-compositor PRIVATE -Wall -Wextra -Werror)
