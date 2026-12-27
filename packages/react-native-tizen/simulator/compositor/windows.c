#include "windows.h"

#include <X11/Xatom.h>
#include <X11/Xutil.h>

#include <stdbool.h>

static void setState(Display *display, Window window, long state) {
  Atom property = XInternAtom(display, "WM_STATE", False);
  long value[] = {state, None};
  XChangeProperty(display, window, property, property, 32, PropModeReplace, (unsigned char *)value, 2);
}

static void setFullscreen(Display *display, Window window) {
  Atom fullscreen = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
  XChangeProperty(
      display,
      window,
      XInternAtom(display, "_NET_WM_STATE", False),
      XA_ATOM,
      32,
      PropModeReplace,
      (unsigned char *)&fullscreen,
      1);
}

static void fillScreen(Display *display, Window window) {
  int screen = DefaultScreen(display);
  XMoveResizeWindow(
      display, window, 0, 0, (unsigned)DisplayWidth(display, screen), (unsigned)DisplayHeight(display, screen));
}

static void show(Display *display, Window window) {
  fillScreen(display, window);
  setState(display, window, NormalState);
  setFullscreen(display, window);
  XMapRaised(display, window);
  XSetInputFocus(display, window, RevertToPointerRoot, CurrentTime);
}

static bool isShown(Display *display, Window window) {
  XWindowAttributes attributes;
  return XGetWindowAttributes(display, window, &attributes) && attributes.map_state == IsViewable;
}

static void configure(Display *display, const XConfigureRequestEvent *request) {
  if (isShown(display, request->window)) {
    fillScreen(display, request->window);
    return;
  }
  XWindowChanges changes = {
      .x = request->x,
      .y = request->y,
      .width = request->width,
      .height = request->height,
      .border_width = 0,
  };
  XConfigureWindow(display, request->window, CWX | CWY | CWWidth | CWHeight | CWBorderWidth, &changes);
}

void windowsHandle(Display *display, const XEvent *event) {
  if (event->type == MapRequest) {
    show(display, event->xmaprequest.window);
  } else if (event->type == ConfigureRequest) {
    configure(display, &event->xconfigurerequest);
  } else if (event->type == UnmapNotify && event->xunmap.send_event) {
    setState(display, event->xunmap.window, WithdrawnState);
  }
}
