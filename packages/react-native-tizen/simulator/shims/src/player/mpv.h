#pragma once

/* The part of libmpv's API the player calls, as mpv/client.h and mpv/render.h
 * of its API 2 declare it: the library is opened at run time, so a runtime starts on a
 * machine that has none. */

#include <stdint.h>

typedef struct MpvHandle MpvHandle;
typedef struct MpvRender MpvRender;

enum { MPV_FORMAT_NONE = 0, MPV_FORMAT_STRING = 1, MPV_FORMAT_FLAG = 3, MPV_FORMAT_DOUBLE = 5 };

enum {
  MPV_EVENT_COMMAND_REPLY = 5,
  MPV_EVENT_END_FILE = 7,
  MPV_EVENT_FILE_LOADED = 8,
  MPV_EVENT_VIDEO_RECONFIG = 17,
  MPV_EVENT_PLAYBACK_RESTART = 21,
  MPV_EVENT_PROPERTY_CHANGE = 22,
};

enum { MPV_END_FILE_REASON_ERROR = 4 };

enum { MPV_ERROR_LOADING_FAILED = -13, MPV_ERROR_NOTHING_TO_PLAY = -16, MPV_ERROR_UNKNOWN_FORMAT = -17 };

typedef struct {
  int id;
  int error;
  uint64_t reply;
  void *data;
} MpvEvent;

typedef struct {
  const char *name;
  int format;
  void *data;
} MpvProperty;

typedef struct {
  int reason;
  int error;
} MpvEndFile;

enum {
  MPV_RENDER_PARAM_INVALID = 0,
  MPV_RENDER_PARAM_API_TYPE = 1,
  MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME = 12,
  MPV_RENDER_PARAM_SKIP_RENDERING = 13,
  MPV_RENDER_PARAM_SW_SIZE = 17,
  MPV_RENDER_PARAM_SW_FORMAT = 18,
  MPV_RENDER_PARAM_SW_STRIDE = 19,
  MPV_RENDER_PARAM_SW_POINTER = 20,
};

enum { MPV_RENDER_UPDATE_FRAME = 1 };

typedef struct {
  int type;
  void *data;
} MpvRenderParam;

typedef struct {
  MpvHandle *(*create)(void);
  int (*initialize)(MpvHandle *);
  void (*terminateDestroy)(MpvHandle *);
  int (*setOptionString)(MpvHandle *, const char *name, const char *value);
  int (*setPropertyString)(MpvHandle *, const char *name, const char *value);
  int (*setProperty)(MpvHandle *, const char *name, int format, void *value);
  int (*getProperty)(MpvHandle *, const char *name, int format, void *value);
  char *(*getPropertyString)(MpvHandle *, const char *name);
  int (*observeProperty)(MpvHandle *, uint64_t reply, const char *name, int format);
  int (*command)(MpvHandle *, const char **words);
  int (*commandAsync)(MpvHandle *, uint64_t reply, const char **words);
  MpvEvent *(*waitEvent)(MpvHandle *, double timeout);
  void (*wakeup)(MpvHandle *);
  void (*free)(void *);
  int (*renderCreate)(MpvRender **, MpvHandle *, MpvRenderParam *);
  void (*renderOnUpdate)(MpvRender *, void (*callback)(void *data), void *data);
  uint64_t (*renderUpdate)(MpvRender *);
  int (*render)(MpvRender *, MpvRenderParam *);
  void (*renderFree)(MpvRender *);
} MpvApi;

/* The library's calls, or NULL where libmpv is not installed. Loaded once and
 * never closed. */
const MpvApi *mpvApi(void);
