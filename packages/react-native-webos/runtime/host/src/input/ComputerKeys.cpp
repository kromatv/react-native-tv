#include "ComputerKeys.h"

#include "../platform/Steam.h"

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_stdinc.h>

#include <array>

namespace rnwebos {

namespace {

constexpr RemoteKey kPlayPause{.eventType = "playPause", .longEventType = "longPlayPause", .isBack = false};
constexpr RemoteKey kSelect{.eventType = "select", .longEventType = "longSelect", .isBack = false};
constexpr RemoteKey kBack{.eventType = "back", .longEventType = {}, .isBack = true};

constexpr SDL_Keycode kFirstPrinted = 0x20;
constexpr SDL_Keycode kLastPrinted = 0x10FFFF;

#if defined(__APPLE__)
// Option writes the third character of a key.
bool isShortcut(SDL_Keymod modifiers) {
  return (modifiers & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) != 0;
}
#else
// AltGr writes the third character of a key, and Windows reports it as Ctrl and the right Alt.
bool isShortcut(SDL_Keymod modifiers) {
  if ((modifiers & (SDL_KMOD_RALT | SDL_KMOD_MODE)) != 0) return false;
  return (modifiers & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) != 0;
}
#endif

std::string utf8(SDL_Keycode character) {
  std::array<char, 5> text{};
  SDL_UCS4ToUTF8(character, text.data());
  return text.data();
}

} // namespace

std::optional<RemoteKey> computerKeyFor(SDL_Scancode scancode) {
  if (scancode == SDL_SCANCODE_SPACE) return isStartedBySteam() ? kSelect : kPlayPause;
  // What A and B type in the keyboard layout Steam gives a program whose owner chose none
  // (docs/reference/steam-deck.md, section 4).
  if (scancode == SDL_SCANCODE_E && isStartedBySteam()) return kBack;
  return std::nullopt;
}

std::optional<std::string> typedKey(const SDL_KeyboardEvent &key) {
  if (isShortcut(key.mod)) return std::nullopt;
  if (key.scancode == SDL_SCANCODE_BACKSPACE) return "Backspace";
  if (const auto button = computerKeyFor(key.scancode); button && button->eventType != kPlayPause.eventType) return std::nullopt;
  const auto character = SDL_GetKeyFromScancode(key.scancode, key.mod, false);
  const bool isPrinted = character >= kFirstPrinted && character <= kLastPrinted && character != SDLK_DELETE;
  return isPrinted ? std::optional(utf8(character)) : std::nullopt;
}

} // namespace rnwebos
