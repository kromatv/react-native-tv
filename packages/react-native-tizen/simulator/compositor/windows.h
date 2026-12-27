/// What a TV's compositor does with an app's window: fullscreen, on top,
/// focused, and told so.

#pragma once

#include <X11/Xlib.h>

/// Answers what an app asks of its windows: to be shown, moved or left.
/// Events about anything else are ignored.
void windowsHandle(Display *display, const XEvent *event);
