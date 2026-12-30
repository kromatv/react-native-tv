#include "ComputerStart.h"

#include "../HostConfig.h"
#include "../logging/LogFile.h"
#include "../updates/ConfiguredUpdates.h"
#include "AppPaths.h"

#include <SDL3/SDL_messagebox.h>

#include <string>

namespace rnwebos {

// The system itself runs one copy of an app, and brings its window to the front.
bool startOnComputer(std::string_view resourceDir) {
  const auto config = loadHostConfig(std::string(resourceDir));
  keepLogsIn(directoryOfUser() / "logs");
  return !startUpdates(config, directoryOfUser() / "updates");
}

void endOnComputer() {
  finishUpdates();
}

void tellStartFailed(std::string_view reason) {
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The app could not start", std::string(reason).c_str(), nullptr);
}

} // namespace rnwebos
