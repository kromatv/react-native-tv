#include "screen.h"

#include "player/plane.h"
#include "simulator_screen.h"

#include <stdatomic.h>
#include <string.h>

#define BLACK 0xff000000u

static atomic_bool watched;
static atomic_uint changes;

bool screenIsWatched(void) {
  return atomic_load(&watched);
}

void screenChanged(void) {
  atomic_fetch_add(&changes, 1);
}

void simulatorScreenWatch(bool isWatched) {
  atomic_store(&watched, isWatched);
}

unsigned simulatorScreenChanges(void) {
  return atomic_load(&changes);
}

/* `color` at `opacity` of 255 on two channels at a time. */
static uint32_t faded(uint32_t color, uint32_t opacity) {
  uint32_t even = (color & 0x00ff00ffu) * opacity + 0x00800080u;
  uint32_t odd = ((color >> 8) & 0x00ff00ffu) * opacity + 0x00800080u;
  even = ((even + ((even >> 8) & 0x00ff00ffu)) >> 8) & 0x00ff00ffu;
  odd = (odd + ((odd >> 8) & 0x00ff00ffu)) & 0xff00ff00u;
  return even | odd;
}

/* Evas multiplies each color by its alpha already. */
static void drawOver(uint32_t *pixels, const uint32_t *window, int width) {
  for (int x = 0; x < width; ++x) pixels[x] = BLACK | (window[x] + faded(pixels[x], 255 - (window[x] >> 24)));
}

static void drawOpaque(uint32_t *pixels, const uint32_t *window, int width) {
  for (int x = 0; x < width; ++x) pixels[x] = BLACK | window[x];
}

static void drawWindow(Ecore_Evas *window, uint32_t *pixels, int stride, SimulatorSize screen) {
  const uint32_t *drawn = ecore_evas_buffer_pixels_get(window);
  int width = 0;
  int height = 0;
  ecore_evas_geometry_get(window, NULL, NULL, &width, &height);
  void (*drawLine)(uint32_t *, const uint32_t *, int) = ecore_evas_alpha_get(window) ? drawOver : drawOpaque;
  int seen = width < screen.width ? width : screen.width;
  for (int y = 0; drawn != NULL && y < height && y < screen.height; ++y) {
    drawLine(pixels + (size_t)y * (size_t)stride, drawn + (size_t)y * (size_t)width, seen);
  }
}

void simulatorScreenDraw(uint32_t *pixels, int stride) {
  SimulatorSize screen = simulatorScreenSize();
  Ecore_Evas *window = simulatorWindow();
  for (int y = 0; y < screen.height; ++y) {
    uint32_t *line = pixels + (size_t)y * (size_t)stride;
    for (int x = 0; x < screen.width; ++x) line[x] = BLACK;
  }
  playerPlanesDraw(pixels, stride, screen.width, screen.height);
  if (window != NULL) drawWindow(window, pixels, stride, screen);
}
