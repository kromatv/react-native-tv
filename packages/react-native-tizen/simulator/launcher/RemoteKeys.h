#pragma once

#include <chrono>
#include <string>
#include <string_view>

namespace rntizen::simulator {

/// The X keysym a Samsung remote sends for the button `name`, such as
/// `XF86Back` for `back`; any other name is a keysym already.
std::string keysymFor(std::string_view name);

/// Sends the app a key going down or up, as the TV's window system does. Main
/// thread only.
void sendKey(const std::string &keysym, bool down);

/// Holds `keysym` for `length`, repeating it as a held button does.
void pressKey(const std::string &keysym, std::chrono::milliseconds length);

/// Types `text`, one character at a time.
void typeText(std::string_view text);

} // namespace rntizen::simulator
