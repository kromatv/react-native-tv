#include "scene.h"

#include <X11/extensions/Xcomposite.h>
#include <X11/extensions/Xfixes.h>

#include <stdio.h>

static const XRenderColor kBlack = {0, 0, 0, 0xffff};

static void markDirty(Scene *scene, int x, int y, int width, int height) {
  XRectangle rectangle = {(short)x, (short)y, (unsigned short)width, (unsigned short)height};
  XserverRegion region = XFixesCreateRegion(scene->display, &rectangle, 1);
  XFixesUnionRegion(scene->display, scene->dirty, scene->dirty, region);
  XFixesDestroyRegion(scene->display, region);
}

static Picture createBuffer(Scene *scene, const XRenderPictFormat *format) {
  int depth = DefaultDepth(scene->display, DefaultScreen(scene->display));
  Pixmap pixmap = XCreatePixmap(
      scene->display, scene->root, (unsigned)scene->width, (unsigned)scene->height, (unsigned)depth);
  Picture buffer = XRenderCreatePicture(scene->display, pixmap, format, 0, NULL);
  XFreePixmap(scene->display, pixmap);
  return buffer;
}

/* A toolkit gives a window an alpha channel only where this selection has an owner. */
static void announce(Display *display, int screen) {
  char name[32];
  snprintf(name, sizeof name, "_NET_WM_CM_S%d", screen);
  Window owner = XCreateSimpleWindow(display, RootWindow(display, screen), -1, -1, 1, 1, 0, 0, 0);
  XSetSelectionOwner(display, XInternAtom(display, name, False), owner, CurrentTime);
}

bool sceneOpen(Scene *scene, Display *display) {
  int screen = DefaultScreen(display);
  int event = 0;
  int error = 0;
  if (!XCompositeQueryExtension(display, &event, &error) || !XRenderQueryExtension(display, &event, &error) ||
      !XFixesQueryExtension(display, &event, &error) || !XDamageQueryExtension(display, &event, &error)) {
    return false;
  }
  *scene = (Scene){
      .display = display,
      .root = RootWindow(display, screen),
      .width = DisplayWidth(display, screen),
      .height = DisplayHeight(display, screen),
      .damageEvent = event + XDamageNotify,
  };
  XCompositeRedirectSubwindows(display, scene->root, CompositeRedirectManual);
  const XRenderPictFormat *format = XRenderFindVisualFormat(display, DefaultVisual(display, screen));
  XRenderPictureAttributes attributes = {.subwindow_mode = IncludeInferiors};
  scene->screen = XRenderCreatePicture(display, scene->root, format, CPSubwindowMode, &attributes);
  scene->buffer = createBuffer(scene, format);
  scene->dirty = XFixesCreateRegion(display, NULL, 0);
  announce(display, screen);
  return true;
}

static void dropLayer(Scene *scene, const SceneLayer *layer) {
  XDamageDestroy(scene->display, layer->damage);
  XRenderFreePicture(scene->display, layer->picture);
}

static void addLayer(Scene *scene, Window window) {
  XWindowAttributes attributes;
  if (scene->layerCount == SCENE_MAX_LAYERS) return;
  if (!XGetWindowAttributes(scene->display, window, &attributes)) return;
  if (attributes.map_state != IsViewable || attributes.class != InputOutput) return;
  const XRenderPictFormat *format = XRenderFindVisualFormat(scene->display, attributes.visual);
  if (format == NULL) return;
  Pixmap pixmap = XCompositeNameWindowPixmap(scene->display, window);
  XRenderPictureAttributes inferiors = {.subwindow_mode = IncludeInferiors};
  scene->layers[scene->layerCount++] = (SceneLayer){
      .window = window,
      .damage = XDamageCreate(scene->display, window, XDamageReportNonEmpty),
      .picture = XRenderCreatePicture(scene->display, pixmap, format, CPSubwindowMode, &inferiors),
      .x = attributes.x,
      .y = attributes.y,
      .width = attributes.width,
      .height = attributes.height,
      .hasAlpha = format->type == PictTypeDirect && format->direct.alphaMask != 0,
  };
  XFreePixmap(scene->display, pixmap);
}

void sceneRead(Scene *scene) {
  Window root = 0;
  Window parent = 0;
  Window *children = NULL;
  unsigned count = 0;
  for (int index = 0; index < scene->layerCount; index += 1) dropLayer(scene, &scene->layers[index]);
  scene->layerCount = 0;
  if (!XQueryTree(scene->display, scene->root, &root, &parent, &children, &count)) return;
  for (unsigned index = 0; index < count; index += 1) addLayer(scene, children[index]);
  if (children != NULL) XFree(children);
  markDirty(scene, 0, 0, scene->width, scene->height);
}

void sceneDamaged(Scene *scene, const XDamageNotifyEvent *event) {
  for (int index = 0; index < scene->layerCount; index += 1) {
    const SceneLayer *layer = &scene->layers[index];
    if (layer->window != event->drawable) continue;
    XserverRegion drawn = XFixesCreateRegion(scene->display, NULL, 0);
    XDamageSubtract(scene->display, layer->damage, None, drawn);
    XFixesTranslateRegion(scene->display, drawn, layer->x, layer->y);
    XFixesUnionRegion(scene->display, scene->dirty, scene->dirty, drawn);
    XFixesDestroyRegion(scene->display, drawn);
    return;
  }
}

static bool isDirty(Scene *scene) {
  int count = 0;
  XRectangle *rectangles = XFixesFetchRegion(scene->display, scene->dirty, &count);
  if (rectangles != NULL) XFree(rectangles);
  return count > 0;
}

bool scenePaint(Scene *scene) {
  Display *display = scene->display;
  if (!isDirty(scene)) return false;
  XFixesSetPictureClipRegion(display, scene->buffer, 0, 0, scene->dirty);
  XRenderFillRectangle(
      display, PictOpSrc, scene->buffer, &kBlack, 0, 0, (unsigned)scene->width, (unsigned)scene->height);
  for (int index = 0; index < scene->layerCount; index += 1) {
    const SceneLayer *layer = &scene->layers[index];
    XRenderComposite(
        display,
        layer->hasAlpha ? PictOpOver : PictOpSrc,
        layer->picture,
        None,
        scene->buffer,
        0,
        0,
        0,
        0,
        layer->x,
        layer->y,
        (unsigned)layer->width,
        (unsigned)layer->height);
  }
  XFixesSetPictureClipRegion(display, scene->screen, 0, 0, scene->dirty);
  XRenderComposite(
      display,
      PictOpSrc,
      scene->buffer,
      None,
      scene->screen,
      0,
      0,
      0,
      0,
      0,
      0,
      (unsigned)scene->width,
      (unsigned)scene->height);
  XFixesSetRegion(display, scene->dirty, NULL, 0);
  XFlush(display);
  return true;
}
