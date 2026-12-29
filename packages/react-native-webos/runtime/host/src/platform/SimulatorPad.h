#pragma once

#include <string_view>

namespace rnwebos {

/// Runs one of the control's `pad-` commands on a controller plugged into SDL
/// alone, so that a computer without one drives the app through the same
/// events: `pad-press <button> [ms]`, `pad-down <button>`, `pad-up <button>`
/// and `pad-axis <axis> <-32768 to 32767>`, by SDL's names of a gamepad.
void runPadCommand(std::string_view command, std::string_view name, std::string_view value);

} // namespace rnwebos
