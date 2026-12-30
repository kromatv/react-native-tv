#include "ComputerStart.h"

#include "../installer/InstallerRun.h"
#include "../logging/LogFile.h"
#include "../updates/ConfiguredUpdates.h"
#include "AppPaths.h"

#include <SDL3/SDL_messagebox.h>

#include <string>

namespace rnwebos {

// The system itself runs one copy of an app, and brings its window to the front.
bool startOnComputer(const HostConfig &config) {
  keepLogsIn(directoryOfUser() / (InstallerRun::current() != nullptr ? "logs/installer" : "logs"));
  return !startUpdates(config, directoryOfUser() / "updates");
}

void endOnComputer() {
  finishUpdates();
}

void tellStartFailed(std::string_view reason) {
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The app could not start", std::string(reason).c_str(), nullptr);
}

} // namespace rnwebos
