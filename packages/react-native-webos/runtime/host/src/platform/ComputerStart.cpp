#include "ComputerStart.h"

namespace rnwebos {

// On Linux what starts the app does this (runtime/linux/app/AppRun).
bool startOnComputer(std::string_view /*resourceDir*/) {
  return true;
}

void endOnComputer() {
  // That script updates the app too.
}

void tellStartFailed(std::string_view /*reason*/) {
  // Its log is on the terminal or in the app's log.txt.
}

} // namespace rnwebos
