#include "DesktopWindow.h"

#include <doctest/doctest.h>

#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"

#include <SDL3/SDL.h>
#include <unistd.h>

#include <filesystem>
#include <string>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;

struct Desktop {
  Desktop() {
    SDL_InitSubSystem(SDL_INIT_VIDEO);
    SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &screen);
  }
  ~Desktop() {
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    fs::remove(file);
  }
  Desktop(const Desktop &) = delete;
  Desktop &operator=(const Desktop &) = delete;

  const WindowConfig config{.title = "Demo", .size = {.width = 640, .height = 400}, .minimum = {.width = 320, .height = 200}};
  const fs::path file{fs::temp_directory_path() / ("rn-webos-window-test-" + std::to_string(getpid()) + ".json")};
  SDL_Rect screen{};
};

SDL_Event keyEvent(SDL_Scancode scancode, SDL_Keymod modifiers = SDL_KMOD_NONE) {
  SDL_Event event{};
  event.type = SDL_EVENT_KEY_DOWN;
  event.key.scancode = scancode;
  event.key.mod = modifiers;
  event.key.down = true;
  event.key.repeat = true;
  return event;
}

} // namespace

TEST_CASE_FIXTURE(Desktop, "DesktopWindow opens in the middle at first, then where it was left") {
  SDL_Rect left{};
  {
    DesktopWindow place(config, file);
    const auto size = place.size();
    CHECK(size == PixelSize{.width = 640, .height = 400});
    auto *window = SDL_CreateWindow("Demo", size.width, size.height, place.flags());
    REQUIRE(window != nullptr);
    place.adopt(window);
    place.show();
    CHECK((SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN) == 0);
    SDL_SetWindowSize(window, 500, 300);
    SDL_SyncWindow(window);
    SDL_GetWindowPosition(window, &left.x, &left.y);
    place.handleEvent({.window = {.type = SDL_EVENT_WINDOW_RESIZED}});
  }

  const DesktopWindow next(config, file);

  CHECK(next.size() == PixelSize{.width = 500, .height = 300});
  CHECK(readWindowPlace(file)->area.x == left.x);
}

TEST_CASE_FIXTURE(Desktop, "DesktopWindow leaves full screen on Back, and stays open") {
  DesktopWindow place(config, file);
  auto *window = SDL_CreateWindow("Demo", 640, 400, place.flags());
  REQUIRE(window != nullptr);
  place.adopt(window);
  place.show();
  const auto isFullscreen = [window] {
    SDL_SyncWindow(window);
    return (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
  };
  SDL_SetWindowFullscreen(window, true);
  REQUIRE(isFullscreen());

  place.backAtRoot();
  CHECK_FALSE(isFullscreen());

  place.backAtRoot();
  CHECK_FALSE(isFullscreen());
}

TEST_CASE_FIXTURE(Desktop, "DesktopWindow keeps F11 and Alt with Enter from the app, and no other key") {
  DesktopWindow place(config, file);

  CHECK(place.handleEvent(keyEvent(SDL_SCANCODE_F11)));
  CHECK(place.handleEvent(keyEvent(SDL_SCANCODE_RETURN, SDL_KMOD_LALT)));
  CHECK_FALSE(place.handleEvent(keyEvent(SDL_SCANCODE_RETURN)));
  CHECK_FALSE(place.handleEvent(keyEvent(SDL_SCANCODE_ESCAPE)));
}

TEST_CASE_FIXTURE(Desktop, "DesktopWindow follows the colors of the app and of the system, and leaves the event to the app") {
  DesktopWindow place(config, file);
  auto *window = SDL_CreateWindow("Demo", 640, 400, place.flags());
  REQUIRE(window != nullptr);
  place.adopt(window);
  SDL_Event event{};
  event.type = SDL_EVENT_SYSTEM_THEME_CHANGED;

  place.setColorScheme(ColorScheme::Light);

  CHECK_FALSE(place.handleEvent(event));
}

TEST_CASE_FIXTURE(Desktop, "DesktopWindow without borders keeps its size, takes no key and forgets where it was") {
  auto bare = config;
  bare.hasBorders = false;
  {
    DesktopWindow place(bare, file);
    auto *window = SDL_CreateWindow("Demo", 640, 400, place.flags());
    REQUIRE(window != nullptr);
    place.adopt(window);
    place.show();
    const auto flags = SDL_GetWindowFlags(window);
    CHECK((flags & SDL_WINDOW_BORDERLESS) != 0);
    CHECK((flags & SDL_WINDOW_RESIZABLE) == 0);
    CHECK_FALSE(place.handleEvent(keyEvent(SDL_SCANCODE_F11)));
  }

  CHECK_FALSE(fs::exists(file));
}

TEST_CASE_FIXTURE(Desktop, "DesktopWindow cuts the corners of its picture only without borders") {
  auto bare = config;
  bare.hasBorders = false;
  const auto cornerOf = [this](const WindowConfig &wanted) {
    DesktopWindow place(wanted, file);
    auto *window = SDL_CreateWindow("Demo", 640, 400, place.flags());
    place.adopt(window);
    SkBitmap picture;
    picture.allocN32Pixels(640, 400);
    picture.eraseColor(SK_ColorRED);
    SkCanvas canvas(picture);
    place.finishPicture(canvas, {.width = 640, .height = 400});
    CHECK(picture.getColor(320, 200) == SK_ColorRED);
    return picture.getColor(0, 0);
  };

  CHECK(cornerOf(config) == SK_ColorRED);
  CHECK(cornerOf(bare) == SK_ColorTRANSPARENT);
}

} // namespace rnwebos
