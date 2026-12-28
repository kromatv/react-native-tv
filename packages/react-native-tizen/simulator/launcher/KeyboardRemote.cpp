#include "KeyboardRemote.h"

#include "RemoteKeys.h"

#include <algorithm>
#include <array>
#include <string>
#include <utility>

namespace rntizen::simulator {

namespace {

constexpr std::array<std::pair<SDL_Keycode, const char *>, 24> kButtons{{
    {SDLK_UP, "Up"},
    {SDLK_DOWN, "Down"},
    {SDLK_LEFT, "Left"},
    {SDLK_RIGHT, "Right"},
    {SDLK_RETURN, "Return"},
    {SDLK_KP_ENTER, "KP_Enter"},
    {SDLK_ESCAPE, "XF86Back"},
    {SDLK_AC_BACK, "XF86Back"},
    {SDLK_BACKSPACE, "BackSpace"},
    {SDLK_F1, "XF86Red"},
    {SDLK_F2, "XF86Green"},
    {SDLK_F3, "XF86Yellow"},
    {SDLK_F4, "XF86Blue"},
    {SDLK_F5, "XF86Info"},
    {SDLK_F6, "XF86ChannelGuide"},
    {SDLK_F7, "XF86PlayBack"},
    {SDLK_MEDIA_PLAY_PAUSE, "XF86PlayBack"},
    {SDLK_MEDIA_PLAY, "XF86AudioPlay"},
    {SDLK_MEDIA_PAUSE, "XF86AudioPause"},
    {SDLK_MEDIA_STOP, "XF86AudioStop"},
    {SDLK_MEDIA_REWIND, "XF86AudioRewind"},
    {SDLK_MEDIA_FAST_FORWARD, "XF86AudioNext"},
    {SDLK_MEDIA_NEXT_TRACK, "XF86NextChapter"},
    {SDLK_MEDIA_PREVIOUS_TRACK, "XF86PreviousChapter"},
}};

} // namespace

void sendAsRemote(const SDL_Event &event) {
  if (event.type == SDL_EVENT_TEXT_INPUT) return typeText(event.text.text);
  if (event.type != SDL_EVENT_KEY_DOWN && event.type != SDL_EVENT_KEY_UP) return;
  const auto *button = std::ranges::find(kButtons, event.key.key, &std::pair<SDL_Keycode, const char *>::first);
  if (button != kButtons.end()) sendKey(button->second, event.type == SDL_EVENT_KEY_DOWN);
}

} // namespace rntizen::simulator
