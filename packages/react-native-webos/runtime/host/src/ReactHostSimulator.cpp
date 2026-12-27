#include "ReactHost.h"

#include "diagnostics/ScreenCapture.h"
#include "diagnostics/ScreenshotFile.h"
#include "platform/MainLoop.h"

#include <chrono>
#include <utility>

namespace rnwebos {

namespace {

constexpr auto kContentPoll = std::chrono::milliseconds(16);
// An app may show nothing for as long as it likes, and is up all the same.
constexpr auto kContentPatience = std::chrono::seconds(10);

} // namespace

bool ReactHost::showsContent() const {
  if (overlays_.errorScreen->isShown()) return true;
  const auto *root = presenter_ != nullptr ? presenter_->rootView() : nullptr;
  return root != nullptr && !root->children().empty();
}

void ReactHost::openSimulatorControlOnceShown(std::chrono::steady_clock::time_point started) {
  if (showsContent() || std::chrono::steady_clock::now() - started >= kContentPatience) return openSimulatorControl();
  MainLoop::get().addTimer(kContentPoll, [weakHost = weakHost_, started] {
    if (const auto host = weakHost.lock()) (*host)->openSimulatorControlOnceShown(started);
  });
}

void ReactHost::openSimulatorControl() {
  diagnostics_.simulatorControl = SimulatorControl::open({
      .pause = [this] { pause(); },
      .resume = [this] { resume(); },
      .exit = [this] { exit(); },
      .screenshot =
          [this](const std::string &path) {
            if (auto capture = captureScene(*scene_)) saveScreenshot(*std::move(capture), path);
          },
      .window = [this](bool shown) { showSimulator(shown); },
      .openUrl = [this](const std::string &url) { openUrl(url); },
      .relaunch =
          [this](const folly::dynamic &parameters) {
            resume();
            relaunch(parameters);
          },
  });
}

} // namespace rnwebos
