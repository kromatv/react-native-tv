/// The windows of the screen, bottom first, and the picture they make together.

#pragma once

#include <X11/Xlib.h>
#include <X11/extensions/Xdamage.h>
#include <X11/extensions/Xrender.h>

#include <stdbool.h>

#define SCENE_MAX_LAYERS 32

typedef struct {
  Window window;
  Damage damage;
  Picture picture;
  int x;
  int y;
  int width;
  int height;
  bool hasAlpha;
} SceneLayer;

typedef struct {
  Display *display;
  Window root;
  int width;
  int height;
  int damageEvent;
  Picture screen;
  Picture buffer;
  XserverRegion dirty;
  SceneLayer layers[SCENE_MAX_LAYERS];
  int layerCount;
} Scene;

/// Takes over drawing the screen. False when the X server cannot compose, or
/// another compositor runs on it.
bool sceneOpen(Scene *scene, Display *display);

/// Reads the windows again, after one appeared, moved, went or changed place.
void sceneRead(Scene *scene);

/// Notes what a window drew: `event` is one of the damage events.
void sceneDamaged(Scene *scene, const XDamageNotifyEvent *event);

/// Draws what changed since the last call. False when nothing did.
bool scenePaint(Scene *scene);
