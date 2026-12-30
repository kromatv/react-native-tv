#include "ComputerStart.h"

#if defined(__APPLE__)
#include "../logging/LogFile.h"
#include "AppPaths.h"

#include <SDL3/SDL_messagebox.h>

#include <string>
#endif

namespace rnwebos {

// On Linux what starts the app does this (runtime/linux/app/AppRun), and on a Mac the system runs one copy.
bool startOnComputer(std::string_view /*resourceDir*/) {
#if defined(__APPLE__)
  keepLogsIn(appPaths().data + "../logs");
#endif
  return true;
}

void endOnComputer() {
  // `rn-linux`'s script updates the app beside it (runtime/linux/app/AppRun).
}

void tellStartFailed([[maybe_unused]] std::string_view reason) {
#if defined(__APPLE__)
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The app could not start", std::string(reason).c_str(), nullptr);
#endif
}

} // namespace rnwebos
