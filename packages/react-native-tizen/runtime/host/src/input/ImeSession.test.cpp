#include "ImeSession.h"

#include "Canvas.test.h"
#include "InputMethod.test.h"

#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace rntizen {

namespace {

constexpr PixelRect kKeyboard{.x = 0, .y = 620, .width = 1920, .height = 460};
constexpr PixelRect kTallerKeyboard{.x = 0, .y = 540, .width = 1920, .height = 540};

class Field final : public ImeClient {
 public:
  void imeCommit(std::string_view) override {}
  void imePreedit(std::string_view, int) override {}
  void imeDeleteSurrounding(int, int) override {}
  std::string imeSurrounding(int &cursor) const override {
    cursor = 0;
    return {};
  }
  void imePanelHidden() override {
    ++panelHidden;
  }

  int panelHidden{0};
};

struct Session {
  const testing::Canvas canvas;
  const testing::InputMethodScope inputMethod;
  std::vector<std::optional<PixelRect>> panels;
  Field field;
  ImeSession ime{canvas.evas(), [this](const auto &panel) { panels.push_back(panel); }};
};

} // namespace

TEST_CASE("ImeSession says where the on-screen keyboard is when it opens, and that it closed") {
  Session session;
  session.ime.begin(session.field, ImeOptions{});
  session.inputMethod.place(kKeyboard);

  session.inputMethod.changeState(ECORE_IMF_INPUT_PANEL_STATE_WILL_SHOW);
  CHECK(session.panels.empty());
  session.inputMethod.changeState(ECORE_IMF_INPUT_PANEL_STATE_SHOW);
  session.inputMethod.changeState(ECORE_IMF_INPUT_PANEL_STATE_HIDE);

  CHECK(session.panels == std::vector<std::optional<PixelRect>>{kKeyboard, std::nullopt});
  CHECK(session.field.panelHidden == 1);
}

TEST_CASE("ImeSession says that the keyboard closed after the field it typed into lost the keyboard") {
  Session session;
  session.ime.begin(session.field, ImeOptions{});
  session.inputMethod.place(kKeyboard);
  session.inputMethod.changeState(ECORE_IMF_INPUT_PANEL_STATE_SHOW);

  session.ime.end();
  session.inputMethod.changeState(ECORE_IMF_INPUT_PANEL_STATE_HIDE);

  CHECK(session.panels == std::vector<std::optional<PixelRect>>{kKeyboard, std::nullopt});
  CHECK(session.field.panelHidden == 0);
}

TEST_CASE("ImeSession follows an open keyboard that moves, and no keyboard that is still opening") {
  Session session;
  session.ime.begin(session.field, ImeOptions{});
  session.inputMethod.changeState(ECORE_IMF_INPUT_PANEL_STATE_WILL_SHOW);

  session.inputMethod.moveTo(kKeyboard);
  CHECK(session.panels.empty());
  session.inputMethod.changeState(ECORE_IMF_INPUT_PANEL_STATE_SHOW);
  session.inputMethod.moveTo(kTallerKeyboard);

  CHECK(session.panels == std::vector<std::optional<PixelRect>>{kKeyboard, kTallerKeyboard});
}

} // namespace rntizen
