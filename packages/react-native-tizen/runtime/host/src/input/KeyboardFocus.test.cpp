#include "KeyboardFocus.h"

#include "Canvas.test.h"
#include "InputMethod.test.h"

#include <doctest/doctest.h>

#include <bit>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace rntizen {

namespace {

using testing::Canvas;

Evas *fakeCanvas(std::uintptr_t address) {
  return std::bit_cast<Evas *>(address);
}

Ecore_Event_Key keyEvent(const char *name, unsigned int keycode) {
  Ecore_Event_Key key{};
  key.keyname = name;
  key.key = name;
  key.keycode = keycode;
  return key;
}

class Field final : public KeyboardClient {
 public:
  bool keyDown(const Ecore_Event_Key &key, bool repeat) override {
    keys.push_back(std::string(repeat ? "repeat " : "down ") + key.key);
    return takesKeys;
  }
  void keyUp(const Ecore_Event_Key &key) override {
    keys.push_back(std::string("up ") + key.key);
  }
  void keyboardLost() override {
    ++lost;
  }
  void imeCommit(std::string_view) override {}
  void imePreedit(std::string_view, int) override {}
  void imeDeleteSurrounding(int, int) override {}
  std::string imeSurrounding(int &cursor) const override {
    cursor = 0;
    return {};
  }
  void imePanelHidden() override {}

  bool takesKeys{true};
  std::vector<std::string> keys;
  int lost{0};
};

} // namespace

TEST_CASE("KeyboardFocus::of finds a canvas's keyboard focus until it is destroyed") {
  auto *canvas = fakeCanvas(0x1000);
  auto *other = fakeCanvas(0x2000);

  {
    KeyboardFocus focus(canvas);

    CHECK(KeyboardFocus::of(canvas) == &focus);
    CHECK(KeyboardFocus::of(other) == nullptr);
  }

  CHECK(KeyboardFocus::of(canvas) == nullptr);
}

TEST_CASE("KeyboardFocus leaves every key to the remote while no field has the keyboard") {
  KeyboardFocus focus(fakeCanvas(0x3000));
  Ecore_Event_Key key{};
  key.keyname = "Return";
  key.key = "Return";
  key.keycode = 36;

  CHECK_FALSE(focus.handleKey(key, true));
  CHECK_FALSE(focus.handleKey(key, false));
}

TEST_CASE("KeyboardFocus gives the focused field its keys, repeats and releases included, until it blurs") {
  const Canvas canvas;
  KeyboardFocus focus(canvas.evas());
  Field field;
  const auto left = keyEvent("Left", 113);

  focus.focus(field, ImeOptions{});
  CHECK(focus.handleKey(left, true));
  CHECK(focus.handleKey(left, true));
  CHECK(focus.handleKey(left, false));
  focus.blur(field);

  CHECK(field.keys == std::vector<std::string>{"down Left", "repeat Left", "up Left"});
  CHECK_FALSE(focus.hasFocus(field));
  CHECK_FALSE(focus.handleKey(left, true));
}

TEST_CASE("KeyboardFocus passes on a key the field leaves, and tells a field it lost the keyboard") {
  const Canvas canvas;
  KeyboardFocus focus(canvas.evas());
  Field first;
  Field second;
  first.takesKeys = false;

  focus.focus(first, ImeOptions{});
  CHECK_FALSE(focus.handleKey(keyEvent("Down", 116), true));
  focus.focus(second, ImeOptions{});

  CHECK(first.lost == 1);
  CHECK(focus.hasFocus(second));
}

TEST_CASE("KeyboardFocus keeps the keyboard with a field focused twice, and a field without it cannot blur it") {
  const Canvas canvas;
  KeyboardFocus focus(canvas.evas());
  Field field;
  Field other;

  focus.focus(field, ImeOptions{});
  focus.focus(field, ImeOptions{});
  focus.blur(other);

  CHECK(focus.hasFocus(field));
  CHECK(field.lost == 0);
}

TEST_CASE("KeyboardFocus keeps a key the field took from the remote after the field blurs, release included") {
  const Canvas canvas;
  KeyboardFocus focus(canvas.evas());
  Field field;
  const auto right = keyEvent("Right", 114);
  focus.focus(field, ImeOptions{});
  REQUIRE(focus.handleKey(right, true));

  focus.blur(field);

  CHECK(focus.handleKey(right, true));
  CHECK(focus.handleKey(right, false));
  CHECK(field.keys == std::vector<std::string>{"down Right"});
  CHECK_FALSE(focus.handleKey(right, false));
}

TEST_CASE("KeyboardFocus keeps a repeat the field refuses from the remote when the field took its key") {
  const Canvas canvas;
  KeyboardFocus focus(canvas.evas());
  Field field;
  const auto left = keyEvent("Left", 113);
  focus.focus(field, ImeOptions{});
  REQUIRE(focus.handleKey(left, true));
  field.takesKeys = false;

  CHECK(focus.handleKey(left, true));
  CHECK(focus.handleKey(left, false));

  CHECK(field.keys == std::vector<std::string>{"down Left", "repeat Left", "up Left"});
}

TEST_CASE("KeyboardFocus keeps a key the input method took from the remote after the field blurs, release included") {
  const Canvas canvas;
  const testing::InputMethodScope inputMethod;
  KeyboardFocus focus(canvas.evas());
  Field field;
  const auto back = keyEvent("XF86Back", 166);
  focus.focus(field, ImeOptions{});
  inputMethod.changeState(ECORE_IMF_INPUT_PANEL_STATE_SHOW);
  REQUIRE(focus.handleKey(back, true));

  inputMethod.changeState(ECORE_IMF_INPUT_PANEL_STATE_HIDE);
  focus.blur(field);

  CHECK(focus.handleKey(back, false));
  CHECK(field.keys.empty());
  CHECK_FALSE(focus.handleKey(back, true));
}

TEST_CASE("KeyboardFocus says where the on-screen keyboard is, whichever field it types into") {
  constexpr PixelRect keyboard{.x = 0, .y = 620, .width = 1920, .height = 460};
  const Canvas canvas;
  const testing::InputMethodScope inputMethod;
  std::vector<std::optional<PixelRect>> panels;
  KeyboardFocus focus(canvas.evas(), [&panels](const auto &panel) { panels.push_back(panel); });
  Field first;
  Field second;
  inputMethod.place(keyboard);

  focus.focus(first, ImeOptions{});
  inputMethod.changeState(ECORE_IMF_INPUT_PANEL_STATE_SHOW);
  focus.focus(second, ImeOptions{});
  inputMethod.changeState(ECORE_IMF_INPUT_PANEL_STATE_HIDE);

  CHECK(panels == std::vector<std::optional<PixelRect>>{keyboard, std::nullopt});
}

} // namespace rntizen
