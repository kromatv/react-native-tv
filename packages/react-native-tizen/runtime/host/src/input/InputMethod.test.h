#pragma once

#include "../views/PixelGeometry.h"

#include <doctest/doctest.h>

#include <Ecore_IMF.h>

#include <cstdlib>

namespace rntizen::testing {

/// An input method registered with Ecore IMF in place of the TV's, whose
/// on-screen keyboard a test opens, moves and closes by hand. It takes every
/// key while the keyboard is open.
class InputMethodScope final {
 public:
  InputMethodScope() {
    static const Ecore_IMF_Context_Info info{
        .id = kId, .description = "Test", .default_locales = "", .canvas_type = "evas", .canvas_required = 1};
    setenv("ECORE_IMF_MODULE", kId, 1);
    ecore_imf_init();
    ecore_imf_module_register(&info, createContext, nullptr);
    panel_ = {};
    state_ = ECORE_IMF_INPUT_PANEL_STATE_HIDE;
  }

  ~InputMethodScope() {
    context_ = nullptr;
    ecore_imf_shutdown();
    unsetenv("ECORE_IMF_MODULE");
  }

  InputMethodScope(const InputMethodScope &) = delete;
  InputMethodScope &operator=(const InputMethodScope &) = delete;

  /// Reports a new state of the panel, as the TV does once it changed.
  void changeState(Ecore_IMF_Input_Panel_State state) const {
    REQUIRE(context_ != nullptr);
    state_ = state;
    ecore_imf_context_input_panel_event_callback_call(context_, ECORE_IMF_INPUT_PANEL_STATE_EVENT, state);
  }

  /// Places the panel without a word to the app.
  void place(const PixelRect &panel) const {
    panel_ = panel;
  }

  /// Reports that the panel moved or changed size.
  void moveTo(const PixelRect &panel) const {
    REQUIRE(context_ != nullptr);
    place(panel);
    ecore_imf_context_input_panel_event_callback_call(context_, ECORE_IMF_INPUT_PANEL_GEOMETRY_EVENT, 0);
  }

 private:
  static constexpr const char *kId = "rn-tizen-test";

  static Ecore_IMF_Context *createContext() {
    static const Ecore_IMF_Context_Class methods{
        .filter_event = takesKey, .input_panel_geometry_get = panelGeometry, .input_panel_state_get = panelState};
    context_ = ecore_imf_context_new(&methods);
    return context_;
  }

  static Eina_Bool takesKey(Ecore_IMF_Context *, Ecore_IMF_Event_Type, Ecore_IMF_Event *) {
    return state_ == ECORE_IMF_INPUT_PANEL_STATE_SHOW ? EINA_TRUE : EINA_FALSE;
  }

  static Ecore_IMF_Input_Panel_State panelState(Ecore_IMF_Context *) {
    return state_;
  }

  static void panelGeometry(Ecore_IMF_Context *, int *x, int *y, int *width, int *height) {
    *x = panel_.x;
    *y = panel_.y;
    *width = panel_.width;
    *height = panel_.height;
  }

  static inline Ecore_IMF_Context *context_{nullptr};
  static inline PixelRect panel_;
  static inline Ecore_IMF_Input_Panel_State state_{ECORE_IMF_INPUT_PANEL_STATE_HIDE};
};

} // namespace rntizen::testing
