#include "ComputerStart.h"

#if defined(__APPLE__)
#include "../logging/LogFile.h"
#include "AppPaths.h"

#include <SDL3/SDL_messagebox.h>
#endif

namespace rnwebos {

// On Linux what starts the app does this (runtime/linux/app/AppRun), and on a Mac the system runs one copy.
bool startOnComputer(const std::string & /*resourceDir*/) {
#if defined(__APPLE__)
  keepLogsIn(appPaths().data + "../logs");
#endif
  return true;
}

// `rn-linux`'s script updates the app beside it (runtime/linux/app/AppRun).
void endOnComputer() {}

void tellStartFailed([[maybe_unused]] const std::string &reason) {
#if defined(__APPLE__)
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The app could not start", reason.c_str(), nullptr);
#endif
}

} // namespace rnwebos
