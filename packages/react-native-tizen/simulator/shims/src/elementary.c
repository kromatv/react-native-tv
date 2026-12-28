#include <Elementary.h>

#include "screen.h"
#include "simulator_screen.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct {
  Ecore_Evas *canvas;
  Evas_Object *object;
  Evas_Object *content;
  Eina_Bool noblank;
} AppWindow;

static AppWindow app;

int elm_init(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return ecore_evas_init();
}

int elm_shutdown(void) {
  if (app.canvas != NULL) ecore_evas_free(app.canvas);
  app = (AppWindow){0};
  return ecore_evas_shutdown();
}

/* The simulator draws in memory with the processor. */
void elm_config_accel_preference_set(const char *preference) {
  (void)preference;
}

SimulatorSize simulatorScreenSize(void) {
  const char *named = getenv("RN_TIZEN_SIMULATOR_SCREEN_SIZE");
  SimulatorSize size = {0, 0};
  if (named == NULL || sscanf(named, "%dx%d", &size.width, &size.height) != 2) return (SimulatorSize){1920, 1080};
  return size.width > 0 && size.height > 0 ? size : (SimulatorSize){1920, 1080};
}

Ecore_Evas *simulatorWindow(void) {
  return app.canvas;
}

/* Evas draws on a thread of its own, in pixels that a new size or alpha frees. */
static Ecore_Evas *idleCanvas(void) {
  evas_sync(ecore_evas_get(app.canvas));
  return app.canvas;
}

static void fitToWindow(void *data, Evas *evas, Evas_Object *object, void *event) {
  (void)data;
  (void)evas;
  (void)event;
  int width = 0;
  int height = 0;
  evas_object_geometry_get(object, NULL, NULL, &width, &height);
  ecore_evas_resize(idleCanvas(), width, height);
  if (app.content != NULL) evas_object_resize(app.content, width, height);
}

static void freeCanvas(void *canvas) {
  ecore_evas_free(canvas);
}

/* A canvas cannot be freed while one of its objects tells of its end. */
static void forgetWindow(void *data, Evas *evas, Evas_Object *object, void *event) {
  (void)evas;
  (void)event;
  if (object != app.object) return;
  app = (AppWindow){0};
  ecore_job_add(freeCanvas, data);
}

static void noteDrawing(void *data, Evas *evas, void *event) {
  (void)data;
  (void)evas;
  const Evas_Event_Render_Post *drawn = event;
  if (drawn != NULL && drawn->updated_area != NULL) screenChanged();
}

Evas_Object *elm_win_add(Evas_Object *parent, const char *name, Elm_Win_Type type) {
  (void)parent;
  (void)type;
  if (app.canvas != NULL) return NULL;
  SimulatorSize size = simulatorScreenSize();
  Ecore_Evas *canvas = ecore_evas_buffer_new(size.width, size.height);
  if (canvas == NULL) return NULL;
  ecore_evas_name_class_set(canvas, name, name);
  /* An empty box: any object that has smart callbacks, as a window's has. */
  Evas_Object *object = evas_object_box_add(ecore_evas_get(canvas));
  app = (AppWindow){.canvas = canvas, .object = object};
  ecore_evas_data_set(canvas, "elm_win", object);
  evas_event_callback_add(ecore_evas_get(canvas), EVAS_CALLBACK_RENDER_POST, noteDrawing, NULL);
  evas_object_event_callback_add(object, EVAS_CALLBACK_RESIZE, fitToWindow, NULL);
  evas_object_event_callback_add(object, EVAS_CALLBACK_DEL, forgetWindow, canvas);
  return object;
}

void elm_win_title_set(Evas_Object *window, const char *title) {
  if (window == app.object) ecore_evas_title_set(app.canvas, title);
}

/* Nothing but the app closes its window. */
void elm_win_autodel_set(Evas_Object *window, Eina_Bool autodel) {
  (void)window;
  (void)autodel;
}

void elm_win_resize_object_add(Evas_Object *window, Evas_Object *content) {
  if (window == app.object) app.content = content;
}

void elm_win_screen_size_get(const Evas_Object *window, int *x, int *y, int *width, int *height) {
  (void)window;
  SimulatorSize size = simulatorScreenSize();
  if (x != NULL) *x = 0;
  if (y != NULL) *y = 0;
  if (width != NULL) *width = size.width;
  if (height != NULL) *height = size.height;
}

void elm_win_alpha_set(Evas_Object *window, Eina_Bool alpha) {
  if (window == app.object) ecore_evas_alpha_set(idleCanvas(), alpha);
}

Eina_Bool elm_win_alpha_get(const Evas_Object *window) {
  return window == app.object ? ecore_evas_alpha_get(app.canvas) : EINA_FALSE;
}

void elm_win_noblank_set(Evas_Object *window, Eina_Bool noblank) {
  if (window == app.object) app.noblank = noblank;
}

Eina_Bool elm_win_noblank_get(const Evas_Object *window) {
  return window == app.object ? app.noblank : EINA_FALSE;
}
