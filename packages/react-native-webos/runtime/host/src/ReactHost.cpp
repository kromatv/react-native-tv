#include "ReactHost.h"

#include "HostFeatureFlags.h"
#include "diagnostics/CrashReporter.h"
#include "diagnostics/DevelopmentLinks.h"
#include "diagnostics/ScreenCapture.h"
#include "diagnostics/ScreenshotFile.h"
#include "logging/Log.h"
#include "modules/AppStateModule.h"
#include "platform/MainLoop.h"
#include "threading/MainThread.h"
#include "tv/MediaSessions.h"

#include <chrono>
#include <format>
#include <utility>

namespace rnwebos {

namespace {

// The TV answers in a few milliseconds, while the window opens: past this the
// app starts with what it has instead of waiting for a service that is down.
constexpr auto kDeviceAnswerBudget = std::chrono::milliseconds(500);

} // namespace

ReactHost::ReactHost(const std::string &resourceDir, const LaunchParameters &launch)
    : config_(loadHostConfig(resourceDir)),
      lifetime_(std::make_shared<ReactHost *>(this)),
      weakHost_(lifetime_) {
  try {
    start(launch);
  } catch (...) {
    stop();
    throw;
  }
}

void ReactHost::start(const LaunchParameters &launch) {
  openMainThreadSync();
  diagnostics_.controlLink = openDevelopmentLinks(config_, [weakHost = weakHost_](const CaptureDone &done) {
    const auto host = weakHost.lock();
    done(host && (*host)->scene_ ? captureScene(*(*host)->scene_) : std::nullopt);
  });
  installCrashReporter();
  const auto asked = std::chrono::steady_clock::now();
  const DeviceProfileRequest deviceRequest(LunaBus::get());
  registerApp(launch);
  overrideFeatureFlagsOnce();
  createWindow();
  readDevice(deviceRequest, asked + kDeviceAnswerBudget);
  log(LogLevel::Info,
      "Starting " + config_.appKey + " on " + device_.modelName + " (" + device_.systemName + " " + device_.platformVersion + ", firmware " +
          device_.buildString + ", " + device_.locale + ")");
  startDevSupport();
  createInstance();
  startPerfMonitor();
  loadBundle();
  input_.remotePresses = std::make_unique<RemotePresses>(
      [this](const RemoteEvent &event) { onRemoteEvent(event); },
      [this](const SDL_KeyboardEvent &key, bool isDown) {
        if (overlays_.errorScreen->isShown() || overlays_.alertDialog->isShown()) return false;
        return input_.keyboardFocus->handleKey(key, isDown);
      });
  input_.pointerInput = std::make_unique<PointerInput>(*scene_, [this](facebook::react::Tag tag) {
    return presenter_ ? presenter_->mountingManager().findView(tag) : nullptr;
  });
#if RN_WEBOS_COMPUTER
  input_.computer = std::make_unique<ComputerSession>(*input_.remotePresses, *input_.pointerInput, [this] {
    log(LogLevel::Info, "The computer slept");
    pause();
    resume();
  });
#endif
  MainLoop::get().setEventHandler([this](const SDL_Event &event) { handleEvent(window_->inSurfacePixels(event)); });
  startSurface();
#if RN_WEBOS_SIMULATOR
  diagnostics_.simulatorControl = SimulatorControl::open({
      .showsContent =
          [this] {
            const auto *root = presenter_ != nullptr ? presenter_->rootView() : nullptr;
            return overlays_.errorScreen->isShown() || (root != nullptr && !root->children().empty());
          },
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
#endif
}

ReactHost::~ReactHost() {
  const auto started = std::chrono::steady_clock::now();
  stop();
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started);
  log(LogLevel::Debug, std::format("React Native stopped in {} ms", elapsed.count()));
  setLogSink(nullptr);
}

void ReactHost::stop() {
  lifetime_.reset();
  diagnostics_.perfMonitor.reset();
  tv_.registration.reset();
  tv_.screenSaver.reset();
#if RN_WEBOS_SIMULATOR
  diagnostics_.simulatorControl.reset();
#endif
  MainLoop::get().setEventHandler(nullptr);
#if RN_WEBOS_COMPUTER
  input_.computer.reset();
#endif
  input_.pointerInput.reset();
  input_.remotePresses.reset();
  closeMainThreadSync();
  if (instanceGate_ != nullptr) instanceGate_->close();
  stopReactNative();
#if RN_WEBOS_COMPUTER
  // A player the app left open ends in a task, and draws with this window's OpenGL until then.
  MainLoop::get().iterate();
#endif
  devSupport_.reset();
  input_.keyboardFocus.reset();
  textMeasurer_.reset();
  overlays_.alertDialog.reset();
  overlays_.errorScreen.reset();
  scene_.reset();
  window_.reset();
}

void ReactHost::startPerfMonitor() {
  if (diagnostics_.controlLink == nullptr) return;
  diagnostics_.perfMonitor = std::make_unique<PerfMonitor>(PerfMonitor::Sources{
      .scene = scene_.get(),
      .controlLink = diagnostics_.controlLink.get(),
      .jsThread = jsThread_,
      .runtimeExecutor = instance_->getBufferedRuntimeExecutor(),
  });
}

void ReactHost::reload() {
  log(LogLevel::Info, "Reloading " + config_.appKey);
  diagnostics_.perfMonitor.reset();
  input_.releaseKeys();
  closeMainThreadSync();
  instanceGate_->close();
  stopReactNative();
  openMainThreadSync();
  overlays_.errorScreen = std::make_unique<ErrorScreen>(*scene_);
  overlays_.alertDialog = std::make_unique<AlertDialog>(*scene_);
  createInstance();
  startPerfMonitor();
  loadBundle();
  startSurface();
}

void ReactHost::stopReactNative() {
  if (jsThread_ == nullptr) return;
  if (instance_ != nullptr) instance_->unregisterFromInspector();
  jsThread_->runWhileParked([this] { presenter_.reset(); });
  jsThread_->runOnQueueSync([this] {
    modules_.reset();
    // Pending timers hold JavaScript functions: the instance must free them
    // before its Hermes runtime, as on iOS, where it owns the TimerManager alone.
    timerManager_.reset();
    instance_.reset();
  });
  jsThread_->quitSynchronous();
}

void ReactHost::exit() {
  log(LogLevel::Info, "Leaving the app");
  MainLoop::get().quit();
}

void ReactHost::setActive(bool isActive) {
  if (isActive_->exchange(isActive) == isActive) return;
  emitDeviceEvent("appStateDidChange", folly::dynamic::object("app_state", AppStateModule::stateName(isActive)));
}

void ReactHost::pause() {
  input_.releaseKeys();
  pauseMediaSessionsForBackground();
  setActive(false);
  releaseMemory();
}

void ReactHost::resume() {
  resumeMediaSessionsForForeground();
  setActive(true);
  scene_->invalidate();
}

void ReactHost::setInitialUrl(const std::string &url) {
  launch_->setInitialUrl(url);
}

void ReactHost::openUrl(const std::string &url) {
  emitDeviceEvent("url", folly::dynamic::object("url", url));
}

} // namespace rnwebos
