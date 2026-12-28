#include "RemoteKeys.h"

#include <simulator_screen.h>

#include <Ecore.h>
#include <Ecore_Input.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace rntizen::simulator {

namespace {

using std::chrono::milliseconds;

constexpr milliseconds kRepeatEvery{100};

constexpr std::array<std::pair<std::string_view, std::string_view>, 24> kButtons{{
    {"left", "Left"},
    {"right", "Right"},
    {"up", "Up"},
    {"down", "Down"},
    {"enter", "Return"},
    {"ok", "Return"},
    {"select", "Return"},
    {"return", "Return"},
    {"back", "XF86Back"},
    {"exit", "XF86Exit"},
    {"info", "XF86Info"},
    {"play", "XF86AudioPlay"},
    {"pause", "XF86AudioPause"},
    {"playpause", "XF86AudioPlayPause"},
    {"stop", "XF86AudioStop"},
    {"rewind", "XF86AudioRewind"},
    {"fastforward", "XF86AudioNext"},
    {"previous", "XF86PreviousChapter"},
    {"next", "XF86NextChapter"},
    {"red", "XF86Red"},
    {"green", "XF86Green"},
    {"yellow", "XF86Yellow"},
    {"blue", "XF86Blue"},
    {"space", "space"},
}};

struct KeyEvent {
  Ecore_Event_Key event{};
  std::string name;
  std::string text;
};

struct HeldKey {
  std::string keysym;
  double releasedAt;
};

// A key's code only tells it from the others that are down.
unsigned int codeOf(const std::string &keysym) {
  static std::vector<std::string> known;
  const auto found = std::ranges::find(known, keysym);
  const auto index = found - known.begin();
  if (found == known.end()) known.push_back(keysym);
  return static_cast<unsigned int>(index) + 1;
}

// A byte of a UTF-8 character after its first.
bool continuesCharacter(char letter) {
  return (std::byte(letter) & std::byte{0xc0}) == std::byte{0x80};
}

std::string textOf(const std::string &keysym) {
  if (keysym == "space") return " ";
  if (keysym == "BackSpace") return "\b";
  if (keysym == "Return") return "\r";
  const bool isOneCharacter = !keysym.empty() && std::ranges::all_of(keysym.substr(1), continuesCharacter);
  return isOneCharacter ? keysym : "";
}

Ecore_Window appWindow() {
  auto *window = simulatorWindow();
  return window != nullptr ? ecore_evas_window_get(window) : 0;
}

void freeEvent(void *key, void *) {
  const std::unique_ptr<KeyEvent> sent(static_cast<KeyEvent *>(key));
}

Eina_Bool repeatKey(void *data) {
  std::unique_ptr<HeldKey> key(static_cast<HeldKey *>(data));
  if (ecore_time_get() < key->releasedAt) {
    sendKey(key->keysym, true);
    static_cast<void>(key.release());
    return ECORE_CALLBACK_RENEW;
  }
  sendKey(key->keysym, false);
  return ECORE_CALLBACK_CANCEL;
}

double seconds(milliseconds time) {
  return std::chrono::duration<double>(time).count();
}

} // namespace

std::string keysymFor(std::string_view name) {
  std::string lower(name);
  std::ranges::transform(lower, lower.begin(), [](unsigned char letter) { return std::tolower(letter); });
  const auto *button = std::ranges::find(kButtons, lower, &std::pair<std::string_view, std::string_view>::first);
  return std::string(button != kButtons.end() ? button->second : name);
}

void sendKey(const std::string &keysym, bool down) {
  auto key = std::make_unique<KeyEvent>(KeyEvent{.name = keysym, .text = textOf(keysym)});
  const char *text = key->text.empty() ? nullptr : key->text.c_str();
  key->event = {
      .keyname = key->name.c_str(),
      .key = key->name.c_str(),
      .string = text,
      .compose = text,
      .window = appWindow(),
      .root_window = appWindow(),
      .event_window = appWindow(),
      .timestamp = ecore_loop_time_get() > 0 ? static_cast<unsigned int>(ecore_time_get() * 1000) : 0,
      .modifiers = 0,
      .same_screen = 1,
      .keycode = codeOf(keysym),
      .data = nullptr,
      .dev = nullptr};
  auto *sent = key.release();
  ecore_event_add(down ? ECORE_EVENT_KEY_DOWN : ECORE_EVENT_KEY_UP, &sent->event, freeEvent, sent);
}

void pressKey(const std::string &keysym, milliseconds length) {
  sendKey(keysym, true);
  const auto step = std::min(length, kRepeatEvery);
  auto key = std::make_unique<HeldKey>(HeldKey{.keysym = keysym, .releasedAt = ecore_time_get() + seconds(length)});
  ecore_timer_add(seconds(step), repeatKey, key.release());
}

void typeText(std::string_view text) {
  std::size_t start = 0;
  while (start < text.size()) {
    std::size_t end = start + 1;
    while (end < text.size() && continuesCharacter(text[end])) ++end;
    const std::string character(text.substr(start, end - start));
    const std::string keysym = character == " " ? "space" : character;
    sendKey(keysym, true);
    sendKey(keysym, false);
    start = end;
  }
}

} // namespace rntizen::simulator
