#include "ReactHost.h"

#include "input/ComputerKeys.h"
#include "logging/Log.h"
#include "modules/DeviceInfoModule.h"
#include "mounting/LogicalScreen.h"
#include "platform/AppPaths.h"
#include "platform/MainLoop.h"
#include "platform/Steam.h"
#include "views/ModalHostView.h"

#include <SDL3/SDL_hints.h>

#include <chrono>
#include <format>

#if RN_WEBOS_COMPUTER
#include "platform/PictureWindow.h"
#endif

namespace rnwebos {

namespace {

facebook::react::Size sizeOf(const DeviceProfile &device) {
  return {
      .width = static_cast<facebook::react::Float>(device.screenWidth),
      .height = static_cast<facebook::react::Float>(device.screenHeight)};
}

// The name an app's config or its launcher gave it, where it has one.
std::string windowTitle(const HostConfig &config) {
  if (config.window) return config.window->title;
  const char *name = SDL_GetHint(SDL_HINT_APP_NAME);
  return name != nullptr ? name : config.appKey;
}

const WindowConfig *windowOnDesktop(const HostConfig &config) {
  return config.window && !isGameMode() ? &*config.window : nullptr;
}

void followRefreshRate(const HostWindow &window) {
  if (const auto rate = window.refreshRate(); rate > 0) {
    MainLoop::get().setFramePeriod(std::chrono::nanoseconds(static_cast<std::int64_t>(1e9 / rate)));
  }
}

} // namespace

void ReactHost::createWindow() {
  window_ = std::make_unique<HostWindow>(HostWindowRequest{
      .title = windowTitle(config_),
      .size = {device_.screenWidth, device_.screenHeight},
      .shaderCacheDirectory = appPaths().cache + "shaders",
      .window = windowOnDesktop(config_),
      .placeFile = appPaths().data + "window.json",
  });
  const auto size = window_->size();
  device_.screenWidth = size.width;
  device_.screenHeight = size.height;
  setCurrentLogicalScreen(sizeOf(device_));
  followRefreshRate(*window_);
  scene_ = std::make_unique<Scene>(*window_);
  input_.keyboardFocus = std::make_unique<KeyboardFocus>(*scene_);
  textMeasurer_ = std::make_shared<SkiaTextMeasurer>(pointScaleFactor(sizeOf(device_)));
  overlays_.errorScreen = std::make_unique<ErrorScreen>(*scene_);
  overlays_.alertDialog = std::make_unique<AlertDialog>(*scene_);
}

void ReactHost::followDisplay() {
  followRefreshRate(*window_);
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

void ReactHost::Input::releaseKeys() const {
#if RN_WEBOS_COMPUTER
  computer->releaseKeys();
#endif
  remotePresses->releaseAll();
  pointerInput->pointerLeft();
  keyboardFocus->releaseKeys();
}

void ReactHost::handleEvent(const SDL_Event &event) {
#if RN_WEBOS_COMPUTER
  if (PictureWindow::takes(event)) return;
#endif
  if (window_->handleEvent(event)) return;
#if RN_WEBOS_COMPUTER
  if (input_.computer->handleEvent(event)) return;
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
      input_.releaseKeys();
      return;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
#if RN_WEBOS_COMPUTER
      input_.computer->focused();
#endif
      return;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
    case SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED:
      followDisplay();
      return;
    case SDL_EVENT_WINDOW_EXPOSED:
      followDisplay();
      scene_->invalidate();
      return;
    default:
      return;
  }
}

bool ReactHost::onKey(const SDL_KeyboardEvent &key, bool isDown) {
  if (overlays_.errorScreen->isShown() || overlays_.alertDialog->isShown()) return false;
  if (input_.keyboardFocus->handleKey(key, isDown)) return true;
#if RN_WEBOS_COMPUTER
  if (!isDown || input_.keyboardFocus->isTaken()) return false;
  if (const auto typed = typedKey(key)) {
    emitDeviceEvent("onHWKeyEvent", folly::dynamic::object("eventType", "keyPress")("key", *typed));
  }
#endif
  return false;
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
