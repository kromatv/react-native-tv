#include "ComputerStart.h"

namespace rnwebos {

// On Linux what starts the app does this (runtime/linux/app/AppRun).
bool startOnComputer(const HostConfig & /*config*/) {
  return true;
}

void endOnComputer() {
  // That script updates the app too.
}

void tellStartFailed(std::string_view /*reason*/) {
  // Its log is on the terminal or in the app's log.txt.
}

} // namespace rnwebos
