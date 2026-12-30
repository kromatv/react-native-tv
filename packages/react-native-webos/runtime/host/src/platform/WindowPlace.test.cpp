#include "WindowPlace.h"

#include <doctest/doctest.h>

#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;

constexpr PixelRect kScreen{.x = 0, .y = 40, .width = 1920, .height = 1040};

struct PlaceFile {
  ~PlaceFile() {
    fs::remove(path);
  }

  std::optional<WindowPlace> of(const std::string &text) const {
    std::ofstream(path) << text;
    return readWindowPlace(path);
  }

  const fs::path path{fs::temp_directory_path() / ("rn-webos-window-place-" + std::to_string(getpid()) + ".json")};
};

} // namespace

TEST_CASE_FIXTURE(PlaceFile, "a window's place is read back as it was written") {
  const WindowPlace place{
      .area = {.x = -1200, .y = 90, .width = 1280, .height = 800}, .maximized = true, .fullscreen = false};

  writeWindowPlace(path, place);

  CHECK(readWindowPlace(path) == place);
}

TEST_CASE_FIXTURE(PlaceFile, "a place that does not read is none") {
  CHECK_FALSE(readWindowPlace(path).has_value());
  CHECK_FALSE(of("").has_value());
  CHECK_FALSE(of("{").has_value());
  CHECK_FALSE(of("[1, 2]").has_value());
  CHECK_FALSE(of(R"({"x": 1, "y": 2, "width": 3})").has_value());
  CHECK_FALSE(of(R"({"x": 1, "y": 2, "width": "3", "height": 4})").has_value());
  CHECK_FALSE(of(R"({"x": 1, "y": 2, "width": 0, "height": 4})").has_value());
  CHECK_FALSE(of(R"({"x": 99999999999999999999})").has_value());
  CHECK(of(R"({"x": 1, "y": 2, "width": 3, "height": 4, "maximized": 1})")->maximized == false);
}

TEST_CASE("a new window opens in the middle of the screen, no larger than it") {
  CHECK(centeredIn(kScreen, {.width = 1280, .height = 800}) == PixelRect{.x = 320, .y = 160, .width = 1280, .height = 800});
  CHECK(centeredIn(kScreen, {.width = 2560, .height = 1600}) == kScreen);
}

TEST_CASE("a window as large as its screen leaves room for its title bar") {
  const auto screen = insideBorders(kScreen, {.top = 31, .left = 8, .bottom = 8, .right = 8});

  CHECK(centeredIn(screen, {.width = 2560, .height = 1600}) ==
        PixelRect{.x = kScreen.x + 8, .y = kScreen.y + 31, .width = kScreen.width - 16, .height = kScreen.height - 39});
}

TEST_CASE("a window is reachable while its title bar can be taken hold of") {
  const std::vector<PixelRect> screens{kScreen, {.x = 1920, .y = 0, .width = 1280, .height = 1024}};

  CHECK(isReachable({.x = 100, .y = 100, .width = 1280, .height = 800}, screens));
  CHECK(isReachable({.x = 3000, .y = 500, .width = 1280, .height = 800}, screens));
  CHECK(isReachable({.x = -1200, .y = 100, .width = 1280, .height = 800}, screens));
  CHECK_FALSE(isReachable({.x = -1240, .y = 100, .width = 1280, .height = 800}, screens));
  CHECK_FALSE(isReachable({.x = 100, .y = -700, .width = 1280, .height = 800}, screens));
  CHECK_FALSE(isReachable({.x = 5000, .y = 100, .width = 1280, .height = 800}, screens));
  CHECK_FALSE(isReachable({.x = 0, .y = 0, .width = 1280, .height = 800}, {}));
}

} // namespace rnwebos
