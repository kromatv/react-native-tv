#include "KeyboardEvents.h"

#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace rntizen {

namespace {

constexpr facebook::react::Size kFullHd{.width = 1920, .height = 1080};
constexpr facebook::react::Size kUhd{.width = 3840, .height = 2160};
constexpr PixelRect kKeyboard{.x = 0, .y = 620, .width = 1920, .height = 460};

using Event = std::pair<std::string, folly::dynamic>;

struct Harness {
  explicit Harness(facebook::react::Size window)
      : panelChanged(keyboardEvents(window, [this](const std::string &name, folly::dynamic payload) {
          events.emplace_back(name, std::move(payload));
        })) {}

  std::vector<Event> events;
  ImePanelListener panelChanged;
};

folly::dynamic payload(int screenX, int screenY, int width, int height) {
  return folly::dynamic::object("duration", 0)("easing", "keyboard")(
      "endCoordinates",
      folly::dynamic::object("screenX", screenX)("screenY", screenY)("width", width)("height", height));
}

} // namespace

TEST_CASE("the keyboard opening and closing sends JavaScript what Android sends") {
  Harness keyboard(kFullHd);

  keyboard.panelChanged(kKeyboard);
  keyboard.panelChanged(std::nullopt);

  CHECK(
      keyboard.events ==
      std::vector<Event>{
          {"keyboardDidShow", payload(0, 620, 1920, 460)}, {"keyboardDidHide", payload(0, 1080, 1920, 0)}});
}

TEST_CASE("the keyboard's place is in points in a 4K window") {
  Harness keyboard(kUhd);

  keyboard.panelChanged(PixelRect{.x = 960, .y = 1240, .width = 1920, .height = 800});

  CHECK(keyboard.events == std::vector<Event>{{"keyboardDidShow", payload(480, 620, 960, 400)}});
}

TEST_CASE("a keyboard whose place the TV does not say covers nothing") {
  Harness keyboard(kFullHd);

  keyboard.panelChanged(PixelRect{});

  CHECK(keyboard.events == std::vector<Event>{{"keyboardDidShow", payload(0, 1080, 1920, 0)}});
}

TEST_CASE("an open keyboard is sent again when it moves, not when it is the same") {
  Harness keyboard(kFullHd);

  keyboard.panelChanged(kKeyboard);
  keyboard.panelChanged(kKeyboard);
  keyboard.panelChanged(PixelRect{.x = 0, .y = 540, .width = 1920, .height = 540});

  CHECK(
      keyboard.events ==
      std::vector<Event>{
          {"keyboardDidShow", payload(0, 620, 1920, 460)}, {"keyboardDidShow", payload(0, 540, 1920, 540)}});
}

TEST_CASE("a keyboard that loses its place as it closes is not sent as opening again") {
  Harness keyboard(kFullHd);

  keyboard.panelChanged(kKeyboard);
  keyboard.panelChanged(PixelRect{});
  keyboard.panelChanged(std::nullopt);

  CHECK(
      keyboard.events ==
      std::vector<Event>{
          {"keyboardDidShow", payload(0, 620, 1920, 460)}, {"keyboardDidHide", payload(0, 1080, 1920, 0)}});
}

TEST_CASE("a keyboard whose place the TV says late is sent again with it") {
  Harness keyboard(kFullHd);

  keyboard.panelChanged(PixelRect{});
  keyboard.panelChanged(kKeyboard);

  CHECK(
      keyboard.events ==
      std::vector<Event>{
          {"keyboardDidShow", payload(0, 1080, 1920, 0)}, {"keyboardDidShow", payload(0, 620, 1920, 460)}});
}

TEST_CASE("a keyboard that never opened sends nothing when it closes") {
  Harness keyboard(kFullHd);

  keyboard.panelChanged(std::nullopt);

  CHECK(keyboard.events.empty());
}

} // namespace rntizen
