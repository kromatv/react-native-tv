#include "Control.h"
#include "TvSpeed.h"

#include <react-native-tizen/react-native-tizen.h>

#include <Ecore.h>
#include <Elementary.h>

#include <cstdio>
#include <cstdlib>
#include <format>
#include <memory>
#include <string>

namespace {

using rntizen::simulator::Control;

constexpr double kContentPollSeconds = 0.016;
// An app may show nothing for as long as it likes, and is up all the same.
constexpr double kContentPatienceSeconds = 10;

struct App {
  const char *resourceDirectory;
  std::string controlPath;
  rn_tizen_host *host{nullptr};
  std::unique_ptr<Control> control;
  double started{0};
  int exitCode{0};
};

Eina_Bool openControlOnceShown(void *data) {
  auto &app = *static_cast<App *>(data);
  const bool isPatient = ecore_time_get() - app.started < kContentPatienceSeconds;
  if (rn_tizen_host_shows_content(app.host) == 0 && isPatient) return ECORE_CALLBACK_RENEW;
  app.control = std::make_unique<Control>(app.controlPath, app.host);
  return ECORE_CALLBACK_CANCEL;
}

void start(void *data) {
  auto &app = *static_cast<App *>(data);
  app.started = ecore_time_get();
  app.host = rn_tizen_host_create(app.resourceDirectory);
  if (app.host == nullptr) {
    app.exitCode = 1;
    ecore_main_loop_quit();
    return;
  }
  if (!app.controlPath.empty()) ecore_timer_add(kContentPollSeconds, openControlOnceShown, &app);
}

Eina_Bool onExitSignal(void *, int, void *) {
  ecore_main_loop_quit();
  return ECORE_CALLBACK_DONE;
}

void useFrameRate() {
  const char *named = std::getenv("RN_TIZEN_SIMULATOR_FRAME_RATE");
  const double framesPerSecond = named != nullptr ? std::strtod(named, nullptr) : 0;
  if (framesPerSecond > 0) ecore_animator_frametime_set(1 / framesPerSecond);
}

} // namespace

int main(int argc, char **argv) {
  if (argc != 2 && argc != 3) {
    std::fputs(std::format("usage: {} <resource-dir> [<control-channel>]\n", argv[0]).c_str(), stderr);
    return 2;
  }
  App app{.resourceDirectory = argv[1], .controlPath = argc == 3 ? argv[2] : "", .control = nullptr};
  rn_tizen_initialize();
  elm_init(argc, argv);
  ecore_event_handler_add(ECORE_EVENT_SIGNAL_EXIT, onExitSignal, nullptr);
  useFrameRate();
  const auto tvSpeed = rntizen::simulator::runAtTvSpeed(std::getenv("RN_TIZEN_SIMULATOR_SLOWNESS"));
  ecore_job_add(start, &app);
  ecore_main_loop_begin();
  app.control.reset();
  rn_tizen_host_destroy(app.host);
  elm_shutdown();
  return app.exitCode;
}
