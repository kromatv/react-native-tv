#pragma once

#include <cstdint>
#include <string>

/// The part of libmpv's client and render APIs the players on a computer use, as
/// `mpv/client.h`, `mpv/render.h` and `mpv/render_gl.h` of its API 2 declare them: the library is
/// opened at run time, so a runtime starts on a machine that has none.
namespace rnwebos::expo::mpv {

struct Handle;
struct RenderContext;

enum class Format : int { None = 0, String = 1, Flag = 3, Double = 5 };

enum class EventId : int {
  None = 0,
  LogMessage = 2,
  SetPropertyReply = 4,
  CommandReply = 5,
  EndFile = 7,
  FileLoaded = 8,
  VideoReconfig = 17,
  Seek = 20,
  PlaybackRestart = 21,
  PropertyChange = 22,
};

inline constexpr int kEndFileError = 4;

struct Event {
  EventId id;
  int error;
  std::uint64_t reply;
  void *data;
};

struct PropertyEvent {
  const char *name;
  Format format;
  void *data;
};

struct EndFileEvent {
  int reason;
  int error;
};

struct LogEvent {
  const char *prefix;
  const char *level;
  const char *text;
};

enum class RenderParamId : int {
  End = 0,
  ApiType = 1,
  OpenGlInitParams = 2,
  OpenGlFbo = 3,
  FlipY = 4,
  BlockForTargetTime = 12,
  DrmDisplayV2 = 16,
  SoftwareSize = 17,
  SoftwareFormat = 18,
  SoftwareStride = 19,
  SoftwarePointer = 20,
};

struct RenderParam {
  RenderParamId id;
  void *data;
};

struct OpenGlInit {
  void *(*getProcAddress)(void *context, const char *name);
  void *context;
};

struct OpenGlFramebuffer {
  int name;
  int width;
  int height;
  int format;
};

struct DrmDisplay {
  int descriptor;
  int crtc;
  int connector;
  void *atomicRequest;
  int renderDescriptor;
};

inline constexpr std::uint64_t kUpdateFrame = 1;

struct Api {
  Handle *(*create)(){nullptr};
  int (*initialize)(Handle *){nullptr};
  void (*terminateDestroy)(Handle *){nullptr};
  int (*setOptionString)(Handle *, const char *name, const char *value){nullptr};
  int (*commandAsync)(Handle *, std::uint64_t reply, const char **words){nullptr};
  int (*setPropertyAsync)(Handle *, std::uint64_t reply, const char *name, Format format, void *value){nullptr};
  char *(*getPropertyString)(Handle *, const char *name){nullptr};
  int (*observeProperty)(Handle *, std::uint64_t reply, const char *name, Format format){nullptr};
  int (*requestLogMessages)(Handle *, const char *level){nullptr};
  Event *(*waitEvent)(Handle *, double timeout){nullptr};
  void (*setWakeupCallback)(Handle *, void (*callback)(void *), void *context){nullptr};
  const char *(*errorString)(int error){nullptr};
  void (*free)(void *){nullptr};
  int (*renderCreate)(RenderContext **, Handle *, RenderParam *){nullptr};
  void (*renderSetUpdateCallback)(RenderContext *, void (*callback)(void *), void *context){nullptr};
  std::uint64_t (*renderUpdate)(RenderContext *){nullptr};
  int (*render)(RenderContext *, RenderParam *){nullptr};
  void (*renderFree)(RenderContext *){nullptr};
};

/// The library's calls, or null where libmpv 2 is not installed. Loaded
/// once and never closed.
const Api *api();

/// Why `api` is null.
const std::string &loadProblem();

} // namespace rnwebos::expo::mpv
