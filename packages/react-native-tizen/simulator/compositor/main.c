/* The TV's compositor, in the simulator: the only client that places windows
 * on the virtual screen and draws them there. An app's window goes fullscreen
 * with the focus; a window that asks for no management, the video plane
 * (simulator/shims/src/player/display.c), stays where its owner puts it. */
#include "scene.h"
#include "windows.h"

#include <poll.h>
#include <stdio.h>
#include <time.h>

#define FRAME_MILLISECONDS 16

static bool rootTaken = false;

static int ignoreError(Display *display, XErrorEvent *error) {
  (void)display;
  if (error->error_code == BadAccess) rootTaken = true;
  return 0;
}

static bool changesWindows(int type) {
  switch (type) {
    case CreateNotify:
    case DestroyNotify:
    case MapNotify:
    case UnmapNotify:
    case ConfigureNotify:
    case ReparentNotify:
    case CirculateNotify:
      return true;
    default:
      return false;
  }
}

static void handleEvents(Scene *scene) {
  bool changed = false;
  while (XPending(scene->display) > 0) {
    XEvent event;
    XNextEvent(scene->display, &event);
    if (event.type == scene->damageEvent) {
      sceneDamaged(scene, (const XDamageNotifyEvent *)&event);
      continue;
    }
    windowsHandle(scene->display, &event);
    changed = changed || changesWindows(event.type);
  }
  if (changed) sceneRead(scene);
}

static long long now(void) {
  struct timespec time;
  clock_gettime(CLOCK_MONOTONIC, &time);
  return time.tv_sec * 1000LL + time.tv_nsec / 1000000;
}

static void run(Scene *scene) {
  struct pollfd connection = {.fd = ConnectionNumber(scene->display), .events = POLLIN};
  long long painted = 0;
  for (;;) {
    handleEvents(scene);
    long long wait = painted + FRAME_MILLISECONDS - now();
    if (wait <= 0) {
      painted = now();
      wait = scenePaint(scene) ? FRAME_MILLISECONDS : -1;
    }
    if (XPending(scene->display) > 0) continue;
    if (poll(&connection, 1, (int)wait) < 0) return;
    if ((connection.revents & (POLLERR | POLLHUP)) != 0) return;
  }
}

int main(void) {
  Display *display = XOpenDisplay(NULL);
  if (display == NULL) {
    fprintf(stderr, "No X server to draw on: is DISPLAY set?\n");
    return 1;
  }
  XSetErrorHandler(ignoreError);
  Scene scene;
  XSelectInput(display, DefaultRootWindow(display), SubstructureRedirectMask | SubstructureNotifyMask);
  bool open = sceneOpen(&scene, display);
  XSync(display, False);
  if (!open || rootTaken) {
    fprintf(stderr, "The X server cannot compose windows, or another program does.\n");
    return 1;
  }
  sceneRead(&scene);
  run(&scene);
  return 0;
}
