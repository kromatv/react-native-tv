#include "HostConfig.h"
#include "ReactHost.h"
#include "intl/IcuData.h"
#include "logging/Log.h"
#include "platform/AppPaths.h"
#include "platform/ComputerStart.h"
#include "platform/LaunchParameters.h"
#include "platform/MainLoop.h"
#include "platform/TerminationSignals.h"
#include "platform/TvSpeed.h"

#include <SDL3/SDL.h>

#include <csignal>
#include <cstdlib>
#include <exception>
#include <memory>
#include <string>
#include <utility>

#if RN_WEBOS_COMPUTER
#include "installer/InstallerRun.h"
#endif

int main(int argc, char **argv) {
  using namespace rnwebos;
  blockTerminationSignals();
#if RN_WEBOS_SIMULATOR
#if defined(SIGPIPE)
  std::signal(SIGPIPE, SIG_IGN);
#endif
  const auto tvSpeed = runAtTvSpeed(std::getenv("RN_WEBOS_SIMULATOR_SLOWNESS"));
#endif
#if defined(__APPLE__)
  // ANGLE draws with Apple's own OpenGL unless it is told (docs/reference/macos-computer.md, section 2).
  setenv("ANGLE_DEFAULT_PLATFORM", "metal", 0);
#endif
  // Without the Back policy the TV keeps the key and closes the app itself
  // (docs/reference/webos-window-input.md, section 2).
  SDL_SetHint(SDL_HINT_WEBOS_ACCESS_POLICY_KEYS_BACK, "true");
  SDL_SetHint(SDL_HINT_WEBOS_CURSOR_SLEEP_TIME, "5000");
  // The app manager keeps one registration per app, and the host's is the one
  // that reads what a relaunch carries; SDL's would also refuse every screen
  // saver (docs/reference/webos-window-input.md, section 15).
  SDL_SetHint(SDL_HINT_WEBOS_REGISTER_APP, "0");
  SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
  auto &loop = MainLoop::get();
  watchTerminationSignals([&loop] {
    loop.post([&loop] {
      log(LogLevel::Info, "Asked to end by a signal");
      loop.quit();
    });
  });
  const auto &resourceDir = appPaths().resource;
#if RN_WEBOS_COMPUTER
  std::unique_ptr<InstallerRun> installer;
#endif
  std::unique_ptr<ReactHost> host;
  try {
    auto config = loadHostConfig(resourceDir);
#if RN_WEBOS_COMPUTER
    hideQueriesInLogs();
    installer = InstallerRun::start(config, {argv, static_cast<std::size_t>(argc)});
    if (!startOnComputer(config)) return installer ? installer->exitCode() : 0;
#endif
    useIcuData(resourceDir);
    host = std::make_unique<ReactHost>(std::move(config), launchParametersOf(argc, argv));
  } catch (const std::exception &error) {
    log(LogLevel::Error, std::string("React Native failed to start: ") + error.what());
#if RN_WEBOS_COMPUTER
    tellStartFailed(error.what());
    endOnComputer();
#endif
    SDL_Quit();
    return 1;
  }
  const int exitCode = loop.run();
  host.reset();
  SDL_Quit();
#if RN_WEBOS_COMPUTER
  endOnComputer();
  if (installer) return installer->exitCode();
#endif
  return exitCode;
}
