#pragma once

#include <string>

namespace rnwebos {

/// Tells the compositor listening at `socket` that someone is there: presses a
/// key no keyboard has through libei, the library compositors take emulated
/// input from. False where libei is not installed or the compositor does not
/// answer within a second. Blocks that long at most.
bool emulateActivity(const std::string &socket);

} // namespace rnwebos
