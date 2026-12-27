#pragma once

#include "ScreenCapture.h"

#include <string>

namespace rnwebos {

/// Writes `capture` as an opaque PNG at `path`, off the calling thread. The
/// file appears once it is whole, so whoever waits for it can read it.
void saveScreenshot(ScreenCapture capture, std::string path);

} // namespace rnwebos
