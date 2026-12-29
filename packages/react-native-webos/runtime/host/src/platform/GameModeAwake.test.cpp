#include "GameModeAwake.h"

#include "../threading/MainLoop.test.h"

#include <SDL3/SDL.h>
#include <doctest/doctest.h>

#include <atomic>
#include <cstdlib>
#include <mutex>
#include <vector>

namespace rnwebos {

namespace {

using namespace std::chrono_literals;

struct Session {
  Session() {
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    REQUIRE(SDL_InitSubSystem(SDL_INIT_VIDEO));
    window = SDL_CreateWindow("film", 100, 100, 0);
    unsetenv("LIBEI_SOCKET");
    unsetenv("GAMESCOPE_WAYLAND_DISPLAY");
  }
  ~Session() {
    SDL_EnableScreenSaver();
    SDL_DestroyWindow(window);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    unsetenv("LIBEI_SOCKET");
    unsetenv("GAMESCOPE_WAYLAND_DISPLAY");
  }
  Session(const Session &) = delete;
  Session &operator=(const Session &) = delete;

  GameModeAwake::Act act() {
    return [this](const std::string &socket) {
      const std::scoped_lock lock(mutex);
      sockets.push_back(socket);
      twice = sockets.size() == 2;
      return works;
    };
  }

  const testing::MainLoopScope mainLoop;
  SDL_Window *window{nullptr};
  bool works{true};
  std::atomic<bool> twice{false};
  std::mutex mutex;
  std::vector<std::string> sockets;
};

} // namespace

TEST_CASE_FIXTURE(Session, "GameModeAwake makes an input again and again while the app keeps the screen on") {
  SDL_DisableScreenSaver();
  works = false;

  {
    const GameModeAwake awake("gamescope-0-ei", 20ms, act());
    CHECK(mainLoop.runUntil(twice));
  }

  CHECK(sockets[0] == "gamescope-0-ei");
}

TEST_CASE_FIXTURE(Session, "GameModeAwake lets the screen dim when nothing asks for it to stay on") {
  SDL_EnableScreenSaver();

  {
    const GameModeAwake awake("gamescope-0-ei", 5ms, act());
    mainLoop.runFor(50ms);
  }

  CHECK(sockets.empty());
}

TEST_CASE_FIXTURE(Session, "GameModeAwake is only there in a Steam Deck's game mode") {
  CHECK(GameModeAwake::ofThisSession() == nullptr);

  setenv("GAMESCOPE_WAYLAND_DISPLAY", "gamescope-0", 1);
  CHECK(GameModeAwake::ofThisSession() != nullptr);

  setenv("LIBEI_SOCKET", "gamescope-0-ei", 1);
  CHECK(GameModeAwake::ofThisSession() != nullptr);
}

} // namespace rnwebos
