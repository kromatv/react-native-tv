#include "ReactHost.h"

#include "logging/Log.h"
#include "modules/DeviceInfoModule.h"
#include "mounting/LogicalScreen.h"
#include "platform/AppPaths.h"
#include "platform/MainLoop.h"
#include "views/ModalHostView.h"

#include <SDL3/SDL_hints.h>

#include <chrono>
#include <format>

namespace rnwebos {

namespace {

facebook::react::Size sizeOf(const DeviceProfile &device) {
  return {
      .width = static_cast<facebook::react::Float>(device.screenWidth),
      .height = static_cast<facebook::react::Float>(device.screenHeight)};
}

// The name an app's launcher gave it, where it has one.
std::string windowTitle(const std::string &appKey) {
  const char *name = SDL_GetHint(SDL_HINT_APP_NAME);
  return name != nullptr ? name : appKey;
}

} // namespace

void ReactHost::createWindow() {
  window_ = std::make_unique<HostWindow>(
      windowTitle(config_.appKey), PixelSize{device_.screenWidth, device_.screenHeight}, appPaths().cache + "shaders");
  const auto size = window_->size();
  device_.screenWidth = size.width;
  device_.screenHeight = size.height;
  setCurrentLogicalScreen(sizeOf(device_));
  followRefreshRate();
  scene_ = std::make_unique<Scene>(*window_);
  input_.keyboardFocus = std::make_unique<KeyboardFocus>(*scene_);
  textMeasurer_ = std::make_shared<SkiaTextMeasurer>(pointScaleFactor(sizeOf(device_)));
  overlays_.errorScreen = std::make_unique<ErrorScreen>(*scene_);
  overlays_.alertDialog = std::make_unique<AlertDialog>(*scene_);
}

void ReactHost::followRefreshRate() const {
  if (const auto rate = window_->refreshRate(); rate > 0) {
    MainLoop::get().setFramePeriod(std::chrono::nanoseconds(static_cast<std::int64_t>(1e9 / rate)));
  }
}

void ReactHost::followDisplay() {
  followRefreshRate();
  if (!window_->followDisplay()) return;
  const auto size = window_->size();
  log(LogLevel::Info, std::format("The window is now {}x{}", size.width, size.height));
  device_.screenWidth = size.width;
  device_.screenHeight = size.height;
  setCurrentLogicalScreen(sizeOf(device_));
  textMeasurer_->setPointScale(pointScaleFactor(sizeOf(device_)));
  if (presenter_) presenter_->resize(sizeOf(device_));
  ModalHostView::followScreen();
  emitDeviceEvent("didUpdateDimensions", dimensionsOf(size.width, size.height));
  scene_->invalidate();
}

void ReactHost::startSurface() {
  presenter_->startSurface(config_.appKey, sizeOf(device_));
}

void ReactHost::emitDeviceEvent(const std::string &eventName, folly::dynamic payload) {
  instanceGate_->callFunctionOnModule(
      "RCTDeviceEventEmitter", "emit", folly::dynamic::array(eventName, std::move(payload)));
}

void ReactHost::showSimulator(bool shown) {
  window_->showSimulator(shown);
  input_.keyboardFocus->windowReplaced();
  scene_->invalidate();
}

void ReactHost::openHandheldInput() {
#if RN_WEBOS_LINUX
  input_.pointerInput->scrollByDragging();
  input_.idleCursor = std::make_unique<IdleCursor>([this] { input_.pointerInput->pointerLeft(); });
  input_.gamepadInput = std::make_unique<GamepadInput>([this](const SDL_KeyboardEvent &key) {
    if (key.down) {
      input_.remotePresses->keyDown(key);
    } else {
      input_.remotePresses->keyUp(key);
    }
  });
#endif
}

void ReactHost::watchPower() {
#if RN_WEBOS_LINUX
  tv_.gameModeAwake = GameModeAwake::ofThisSession();
  tv_.suspendWatch = std::make_unique<SuspendWatch>([this] {
    log(LogLevel::Info, "The computer slept");
    pause();
    resume();
  });
#endif
}

void ReactHost::releaseKeys() {
#if RN_WEBOS_LINUX
  input_.gamepadInput->releaseAll();
#endif
  input_.remotePresses->releaseAll();
  input_.pointerInput->pointerLeft();
  input_.keyboardFocus->releaseKeys();
}

void ReactHost::handleEvent(const SDL_Event &event) {
#if RN_WEBOS_LINUX
  input_.idleCursor->handleEvent(event);
  if (input_.gamepadInput->handleEvent(event)) return;
#endif
  if (!overlays_.errorScreen->isShown() && input_.pointerInput->handleEvent(event)) return;
  switch (event.type) {
    case SDL_EVENT_KEY_DOWN:
      // The TV reports the pointer going away as a key
      // (docs/reference/webos-window-input.md, section 9).
      if (event.key.scancode == SDL_SCANCODE_WEBOS_CURSOR_HIDE) input_.pointerInput->pointerLeft();
      input_.remotePresses->keyDown(event.key);
      return;
    case SDL_EVENT_KEY_UP:
      input_.remotePresses->keyUp(event.key);
      return;
    case SDL_EVENT_TEXT_INPUT:
    case SDL_EVENT_TEXT_EDITING:
    case SDL_EVENT_SCREEN_KEYBOARD_SHOWN:
    case SDL_EVENT_SCREEN_KEYBOARD_HIDDEN:
      if (overlays_.errorScreen->isShown() || overlays_.alertDialog->isShown()) return;
      input_.keyboardFocus->handleTextEvent(event);
      return;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      if (window_->isSimulatorShown()) return showSimulator(false);
      [[fallthrough]];
    case SDL_EVENT_QUIT:
      exit();
      return;
    case SDL_EVENT_DID_ENTER_BACKGROUND:
      pause();
      return;
    case SDL_EVENT_DID_ENTER_FOREGROUND:
      resume();
      return;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
      releaseKeys();
      return;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
#if RN_WEBOS_LINUX
      input_.gamepadInput->wake();
#endif
      return;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
    case SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED:
      followDisplay();
      return;
    case SDL_EVENT_WINDOW_EXPOSED:
      scene_->invalidate();
      return;
    default:
      return;
  }
}

void ReactHost::onRemoteEvent(const RemoteEvent &event) {
  if (overlays_.errorScreen->isShown()) {
    if (event.isBack) exit();
    return;
  }
  if (overlays_.alertDialog->isShown()) {
    overlays_.alertDialog->handle(event);
    return;
  }
  if (event.isBack) {
    if (!ModalHostView::requestCloseTopmost(*scene_)) emitDeviceEvent("hardwareBackPress", nullptr);
    return;
  }
  emitDeviceEvent(
      "onHWKeyEvent",
      folly::dynamic::object("eventType", std::string(event.eventType))("eventKeyAction", event.keyAction));
}

} // namespace rnwebos
