#define _GNU_SOURCE

#include "plane.h"

#include "../screen.h"

#include <pthread.h>
#include <stdlib.h>
#if defined(_WIN32)
#include <malloc.h>
#endif
#include <string.h>

#define ALIGNMENT 64
#define PIXELS_PER_ALIGNMENT (ALIGNMENT / sizeof(uint32_t))

typedef struct {
  uint32_t *pixels;
  int width;
  int height;
  int stride;
} Picture;

typedef struct {
  int x;
  int y;
  int width;
  int height;
} Area;

struct PlayerPlane {
  const MpvApi *mpv;
  MpvRender *render;
  pthread_t thread;
  PlayerPlane *next;

  /* Held while mpv draws, which it does for one caller at a time. */
  pthread_mutex_t drawing;
  Picture drawn;

  /* Guards everything below. */
  pthread_mutex_t mutex;
  pthread_cond_t wake;
  bool updated;
  bool closing;
  bool visible;
  Area area;
  Picture shown;
  /* mpv went on to another picture than the one shown. */
  bool skipped;
};

static pthread_mutex_t planesMutex = PTHREAD_MUTEX_INITIALIZER;
static PlayerPlane *planes;

static Area areaOf(PlayerPlane *plane) {
  pthread_mutex_lock(&plane->mutex);
  Area area = plane->area;
  pthread_mutex_unlock(&plane->mutex);
  return area;
}

static uint32_t *newPixels(size_t size) {
#if defined(_WIN32)
  return _aligned_malloc(size, ALIGNMENT);
#else
  void *pixels = NULL;
  return posix_memalign(&pixels, ALIGNMENT, size) == 0 ? pixels : NULL;
#endif
}

static void freePixels(uint32_t *pixels) {
#if defined(_WIN32)
  _aligned_free(pixels);
#else
  free(pixels);
#endif
}

static bool fit(Picture *picture, int width, int height) {
  if (picture->pixels != NULL && picture->width == width && picture->height == height) return true;
  int lines = (int)((width + PIXELS_PER_ALIGNMENT - 1) / PIXELS_PER_ALIGNMENT);
  int stride = lines * (int)PIXELS_PER_ALIGNMENT;
  freePixels(picture->pixels);
  *picture = (Picture){.width = width, .height = height, .stride = stride};
  picture->pixels = newPixels((size_t)stride * (size_t)height * sizeof(uint32_t));
  return picture->pixels != NULL;
}

static void show(PlayerPlane *plane) {
  pthread_mutex_lock(&plane->mutex);
  Picture previous = plane->shown;
  plane->shown = plane->drawn;
  plane->drawn = previous;
  plane->skipped = false;
  pthread_mutex_unlock(&plane->mutex);
}

/* mpv counts a picture as played once it is drawn or skipped. */
static void skipPicture(PlayerPlane *plane) {
  int skip = 1;
  MpvRenderParam params[] = {{MPV_RENDER_PARAM_SKIP_RENDERING, &skip}, {MPV_RENDER_PARAM_INVALID, NULL}};
  pthread_mutex_lock(&plane->drawing);
  plane->mpv->render(plane->render, params);
  pthread_mutex_unlock(&plane->drawing);
  pthread_mutex_lock(&plane->mutex);
  plane->skipped = true;
  pthread_mutex_unlock(&plane->mutex);
}

/* With `inTime`, returns once the picture is due. */
static void drawPicture(PlayerPlane *plane, int inTime) {
  Area area = areaOf(plane);
  if (area.width <= 0 || area.height <= 0) {
    skipPicture(plane);
    return;
  }
  pthread_mutex_lock(&plane->drawing);
  if (fit(&plane->drawn, area.width, area.height)) {
    int size[] = {area.width, area.height};
    size_t lineBytes = (size_t)plane->drawn.stride * sizeof(uint32_t);
    char format[] = "bgr0";
    MpvRenderParam params[] = {
        {MPV_RENDER_PARAM_SW_SIZE, size},
        {MPV_RENDER_PARAM_SW_FORMAT, format},
        {MPV_RENDER_PARAM_SW_STRIDE, &lineBytes},
        {MPV_RENDER_PARAM_SW_POINTER, plane->drawn.pixels},
        {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME, &inTime},
        {MPV_RENDER_PARAM_INVALID, NULL}};
    if (plane->mpv->render(plane->render, params) >= 0) show(plane);
  }
  pthread_mutex_unlock(&plane->drawing);
}

static void onUpdate(void *data) {
  PlayerPlane *plane = data;
  pthread_mutex_lock(&plane->mutex);
  plane->updated = true;
  pthread_cond_signal(&plane->wake);
  pthread_mutex_unlock(&plane->mutex);
}

static bool waitForUpdate(PlayerPlane *plane) {
  pthread_mutex_lock(&plane->mutex);
  while (!plane->updated && !plane->closing) pthread_cond_wait(&plane->wake, &plane->mutex);
  plane->updated = false;
  bool open = !plane->closing;
  pthread_mutex_unlock(&plane->mutex);
  return open;
}

static void *followPictures(void *data) {
  PlayerPlane *plane = data;
  while (waitForUpdate(plane)) {
    if ((plane->mpv->renderUpdate(plane->render) & MPV_RENDER_UPDATE_FRAME) == 0) continue;
    if (screenIsWatched()) {
      drawPicture(plane, 1);
      screenChanged();
    } else {
      skipPicture(plane);
    }
  }
  return NULL;
}

static void freePlane(PlayerPlane *plane) {
  pthread_mutex_destroy(&plane->drawing);
  pthread_mutex_destroy(&plane->mutex);
  pthread_cond_destroy(&plane->wake);
  freePixels(plane->drawn.pixels);
  freePixels(plane->shown.pixels);
  free(plane);
}

static bool start(PlayerPlane *plane, MpvHandle *handle) {
  char software[] = "sw";
  MpvRenderParam params[] = {{MPV_RENDER_PARAM_API_TYPE, software}, {MPV_RENDER_PARAM_INVALID, NULL}};
  if (plane->mpv->renderCreate(&plane->render, handle, params) < 0) return false;
  if (pthread_create(&plane->thread, NULL, followPictures, plane) != 0) {
    plane->mpv->renderFree(plane->render);
    return false;
  }
  plane->mpv->renderOnUpdate(plane->render, onUpdate, plane);
  return true;
}

PlayerPlane *playerPlaneOpen(const MpvApi *mpv, MpvHandle *handle) {
  PlayerPlane *plane = calloc(1, sizeof *plane);
  if (plane == NULL) return NULL;
  plane->mpv = mpv;
  pthread_mutex_init(&plane->drawing, NULL);
  pthread_mutex_init(&plane->mutex, NULL);
  pthread_cond_init(&plane->wake, NULL);
  if (!start(plane, handle)) {
    freePlane(plane);
    return NULL;
  }
  pthread_mutex_lock(&planesMutex);
  plane->next = planes;
  planes = plane;
  pthread_mutex_unlock(&planesMutex);
  return plane;
}

static void leaveScreen(const PlayerPlane *plane) {
  pthread_mutex_lock(&planesMutex);
  PlayerPlane **link = &planes;
  while (*link != plane) link = &(*link)->next;
  *link = plane->next;
  pthread_mutex_unlock(&planesMutex);
}

void playerPlaneClose(PlayerPlane *plane) {
  leaveScreen(plane);
  pthread_mutex_lock(&plane->mutex);
  plane->closing = true;
  pthread_cond_signal(&plane->wake);
  pthread_mutex_unlock(&plane->mutex);
  pthread_join(plane->thread, NULL);
  plane->mpv->renderOnUpdate(plane->render, NULL, NULL);
  plane->mpv->renderFree(plane->render);
  freePlane(plane);
  screenChanged();
}

bool playerPlaneIsVisible(PlayerPlane *plane) {
  pthread_mutex_lock(&plane->mutex);
  bool visible = plane->visible;
  pthread_mutex_unlock(&plane->mutex);
  return visible;
}

void playerPlaneShow(PlayerPlane *plane, bool visible) {
  pthread_mutex_lock(&plane->mutex);
  plane->visible = visible;
  pthread_mutex_unlock(&plane->mutex);
  screenChanged();
}

void playerPlanePlace(PlayerPlane *plane, int x, int y, int width, int height) {
  pthread_mutex_lock(&plane->mutex);
  plane->area = (Area){x, y, width, height};
  pthread_mutex_unlock(&plane->mutex);
  screenChanged();
}

static int most(int left, int right) {
  return left > right ? left : right;
}

static int least(int left, int right) {
  return left < right ? left : right;
}

static void copyPicture(const PlayerPlane *plane, uint32_t *pixels, int stride, int width, int height) {
  const Picture *picture = &plane->shown;
  int left = most(plane->area.x, 0);
  int right = least(plane->area.x + least(plane->area.width, picture->width), width);
  int bottom = least(plane->area.y + least(plane->area.height, picture->height), height);
  if (picture->pixels == NULL || right <= left) return;
  for (int y = most(plane->area.y, 0); y < bottom; ++y) {
    const uint32_t *line = picture->pixels + (size_t)(y - plane->area.y) * (size_t)picture->stride;
    memcpy(pixels + (size_t)y * (size_t)stride + left, line + (left - plane->area.x), (size_t)(right - left) * sizeof *pixels);
  }
}

static bool showsItsPicture(PlayerPlane *plane) {
  pthread_mutex_lock(&plane->mutex);
  bool fits = plane->shown.width == plane->area.width && plane->shown.height == plane->area.height;
  bool current = fits && !plane->skipped;
  pthread_mutex_unlock(&plane->mutex);
  return current;
}

void playerPlanesDraw(uint32_t *pixels, int stride, int width, int height) {
  pthread_mutex_lock(&planesMutex);
  for (PlayerPlane *plane = planes; plane != NULL; plane = plane->next) {
    if (!playerPlaneIsVisible(plane)) continue;
    if (!showsItsPicture(plane)) drawPicture(plane, 0);
    pthread_mutex_lock(&plane->mutex);
    copyPicture(plane, pixels, stride, width, height);
    pthread_mutex_unlock(&plane->mutex);
  }
  pthread_mutex_unlock(&planesMutex);
}
