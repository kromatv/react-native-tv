#include "GameModeAwake.h"

#include "../logging/Log.h"
#include "../threading/ThreadName.h"
#include "EmulatedInput.h"

#include <SDL3/SDL_video.h>

#include <chrono>
#include <cstdlib>
#include <utility>

namespace rnwebos {

namespace {

// The shortest wait Steam offers before it dims is a minute.
constexpr std::chrono::seconds kPeriod{25};

std::string socketOfSession() {
  if (const char *socket = std::getenv("LIBEI_SOCKET"); socket != nullptr && *socket != '\0') return socket;
  const char *display = std::getenv("GAMESCOPE_WAYLAND_DISPLAY");
  return display != nullptr && *display != '\0' ? std::string(display) + "-ei" : std::string();
}

} // namespace

std::unique_ptr<GameModeAwake> GameModeAwake::ofThisSession() {
  auto socket = socketOfSession();
  if (socket.empty()) return nullptr;
  return std::make_unique<GameModeAwake>(std::move(socket), kPeriod, emulateActivity);
}

GameModeAwake::GameModeAwake(std::string socket, std::chrono::milliseconds period, Act act)
    : socket_(std::move(socket)), period_(period), act_(std::move(act)), thread_([this] { run(); }) {
  check();
}

GameModeAwake::~GameModeAwake() {
  MainLoop::get().removeTimer(timer_);
  {
    const std::scoped_lock lock(mutex_);
    closing_ = true;
  }
  changed_.notify_one();
}

void GameModeAwake::check() {
  timer_ = MainLoop::get().addTimer(period_, [this] { check(); });
  if (SDL_ScreenSaverEnabled() || SDL_GetKeyboardFocus() == nullptr) return;
  {
    const std::scoped_lock lock(mutex_);
    due_ = true;
  }
  changed_.notify_one();
}

void GameModeAwake::run() {
  nameThisThread("rn-awake");
  bool worked = true;
  std::unique_lock lock(mutex_);
  while (true) {
    changed_.wait(lock, [this] { return due_ || closing_; });
    if (closing_) return;
    due_ = false;
    lock.unlock();
    const bool works = act_(socket_);
    if (!works && std::exchange(worked, works)) {
      log(LogLevel::Warning, "The screen may dim during a film: the compositor takes no emulated input");
    }
    worked = works;
    lock.lock();
  }
}

} // namespace rnwebos
