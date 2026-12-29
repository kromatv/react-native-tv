#include "IdleCursor.h"

#include "../threading/MainLoop.test.h"

#include <SDL3/SDL.h>
#include <doctest/doctest.h>

namespace rnwebos {

namespace {

struct Pointer {
  Pointer() {
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    REQUIRE(SDL_InitSubSystem(SDL_INIT_VIDEO));
    SDL_ShowCursor();
  }
  ~Pointer() {
    SDL_ShowCursor();
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
  }
  Pointer(const Pointer &) = delete;
  Pointer &operator=(const Pointer &) = delete;

  const testing::MainLoopScope mainLoop;
};

SDL_Event moved(float distance) {
  SDL_Event event{};
  event.type = SDL_EVENT_MOUSE_MOTION;
  event.motion.xrel = distance;
  return event;
}

SDL_Event keyPressed() {
  SDL_Event event{};
  event.type = SDL_EVENT_KEY_DOWN;
  return event;
}

} // namespace

TEST_CASE_FIXTURE(Pointer, "IdleCursor shows the cursor while the mouse moves and hides it at a key") {
  int hidden = 0;
  IdleCursor cursor([&] { ++hidden; });
  CHECK_FALSE(SDL_CursorVisible());
  CHECK(hidden == 1);

  cursor.handleEvent(moved(4));
  CHECK(SDL_CursorVisible());

  cursor.handleEvent(keyPressed());
  CHECK_FALSE(SDL_CursorVisible());
  CHECK(hidden == 2);
}

TEST_CASE_FIXTURE(Pointer, "IdleCursor hides the cursor of a mouse at rest, once") {
  int hidden = 0;
  IdleCursor cursor([&] { ++hidden; }, std::chrono::milliseconds(20));

  cursor.handleEvent(moved(4));
  cursor.handleEvent(moved(4));
  mainLoop.runFor(std::chrono::milliseconds(80));

  CHECK_FALSE(SDL_CursorVisible());
  CHECK(hidden == 2);
}

TEST_CASE_FIXTURE(Pointer, "IdleCursor stays hidden for a mouse event that went nowhere") {
  IdleCursor cursor([] {});

  cursor.handleEvent(moved(0));

  CHECK_FALSE(SDL_CursorVisible());
}

} // namespace rnwebos
