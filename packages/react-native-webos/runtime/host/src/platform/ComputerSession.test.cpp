#include "ComputerSession.h"

#include "../render/Scene.h"
#include "../threading/MainLoop.test.h"

#include <SDL3/SDL.h>
#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace rnwebos {

namespace {

struct App {
  App() {
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    REQUIRE(SDL_InitSubSystem(SDL_INIT_VIDEO));
  }
  ~App() {
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
  }
  App(const App &) = delete;
  App &operator=(const App &) = delete;

  static SDL_Event button(bool down) {
    SDL_Event event{};
    event.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
    event.gbutton.button = SDL_GAMEPAD_BUTTON_DPAD_UP;
    return event;
  }

  const testing::MainLoopScope mainLoop;
  Scene scene{PixelSize{.width = 400, .height = 300}};
  std::vector<std::string> events;
  RemotePresses keys{[this](const RemoteEvent &event) { events.emplace_back(event.eventType); }};
  PointerInput pointer{scene, [](facebook::react::Tag) { return nullptr; }};
};

} // namespace

TEST_CASE_FIXTURE(App, "a controller drives the app as the remote does") {
  ComputerSession computer(keys, pointer, [] {});
  computer.focused();

  CHECK(computer.handleEvent(button(true)));
  CHECK(computer.handleEvent(button(false)));

  CHECK(events == std::vector<std::string>{"up"});
}

TEST_CASE_FIXTURE(App, "a button held when the app loses the focus is let go of") {
  ComputerSession computer(keys, pointer, [] {});
  computer.handleEvent(button(true));

  computer.releaseKeys();
  events.clear();

  CHECK(computer.handleEvent(button(false)));
  CHECK(events.empty());
}

TEST_CASE_FIXTURE(App, "an event of the keyboard is left to the app") {
  ComputerSession computer(keys, pointer, [] {});
  SDL_Event key{};
  key.type = SDL_EVENT_KEY_DOWN;

  CHECK_FALSE(computer.handleEvent(key));
}

} // namespace rnwebos
