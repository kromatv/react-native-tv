#include "SimulatorControl.h"

#include "../input/RemoteKeyMap.h"
#include "../logging/Log.h"
#include "../threading/MainThread.h"
#include "MainLoop.h"

#include <SDL3/SDL.h>
#include <fast_float/fast_float.h>
#include <fcntl.h>
#include <folly/json.h>
#include <poll.h>
#include <sys/stat.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace rnwebos {

namespace {

constexpr std::size_t kMaxLine = 4096;
constexpr auto kPressLength = std::chrono::milliseconds(60);

constexpr std::string_view kShift = "Shift+";
constexpr SDL_Keymod kShiftDown = SDL_KMOD_LSHIFT;

struct Key {
  SDL_Scancode scancode;
  SDL_Keymod modifiers;
};

void sendKey(Key key, bool down) {
  SDL_Event event{.key = {.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP,
                          .timestamp = SDL_GetTicksNS(),
                          .scancode = key.scancode,
                          .key = SDL_GetKeyFromScancode(key.scancode, key.modifiers, false),
                          .mod = key.modifiers,
                          .down = down}};
  SDL_PushEvent(&event);
}

void pressKey(Key key, std::chrono::milliseconds length) {
  sendKey(key, true);
  MainLoop::get().addTimer(length, [key] { sendKey(key, false); });
}

// SDL frees the text of its own events only: this one's is kept until the
// loop has dispatched it, which it does before it runs what was posted.
void sendText(SDL_EventType type, std::string_view text) {
  auto kept = std::make_shared<const std::string>(text);
  const auto now = SDL_GetTicksNS();
  auto event =
      type == SDL_EVENT_TEXT_EDITING
          ? SDL_Event{.edit = {.type = type, .timestamp = now, .text = kept->c_str(), .start = -1, .length = -1}}
          : SDL_Event{.text = {.type = type, .timestamp = now, .text = kept->c_str()}};
  SDL_PushEvent(&event);
  MainLoop::get().post([kept = std::move(kept)]() mutable { kept.reset(); });
}

bool &isComposing() {
  static bool composing = false;
  return composing;
}

void compose(std::string_view text) {
  isComposing() = !text.empty();
  sendText(SDL_EVENT_TEXT_EDITING, text);
}

// As SDL's webOS backend commits: the composition emptied, then the text.
void commitText(std::string_view text) {
  if (std::exchange(isComposing(), false)) sendText(SDL_EVENT_TEXT_EDITING, {});
  sendText(SDL_EVENT_TEXT_INPUT, text);
}

void sendKeyboardState(std::string_view state) {
  if (state != "shown" && state != "hidden") {
    log(LogLevel::Warning, "The simulator's keyboard is shown or hidden, not " + std::string(state));
    return;
  }
  const SDL_EventType type = state == "shown" ? SDL_EVENT_SCREEN_KEYBOARD_SHOWN : SDL_EVENT_SCREEN_KEYBOARD_HIDDEN;
  SDL_Event event{.common = {.type = type, .timestamp = SDL_GetTicksNS()}};
  SDL_PushEvent(&event);
}

std::pair<std::string_view, std::string_view> splitWord(std::string_view text) {
  const auto space = text.find(' ');
  if (space == std::string_view::npos) return {text, {}};
  return {text.substr(0, space), text.substr(space + 1)};
}

void runKeyCommand(std::string_view command, std::string_view arguments) {
  auto [name, rest] = splitWord(arguments);
  const bool shifted = name.starts_with(kShift);
  if (shifted) name.remove_prefix(kShift.size());
  const Key key{.scancode = scancodeForKeyName(name), .modifiers = shifted ? kShiftDown : SDL_Keymod{}};
  if (key.scancode == SDL_SCANCODE_UNKNOWN) {
    log(LogLevel::Warning, "The simulator has no remote key named " + std::string(name));
    return;
  }
  if (command == "key-down") return sendKey(key, true);
  if (command == "key-up") return sendKey(key, false);
  auto length = kPressLength;
  if (command == "key-hold") {
    int milliseconds = 0;
    std::from_chars(rest.data(), rest.data() + rest.size(), milliseconds);
    if (milliseconds > 0) length = std::chrono::milliseconds(milliseconds);
  }
  pressKey(key, length);
}

float number(std::string_view text) {
  float value = 0;
  fast_float::from_chars(text.data(), text.data() + text.size(), value);
  return value;
}

void runPointerCommand(std::string_view command, std::string_view arguments) {
  static float x = 0;
  static float y = 0;
  const auto [first, second] = splitWord(arguments);
  SDL_Event event{};
  if (command == "pointer-move") {
    x = number(first);
    y = number(second);
    event = {.motion = {.type = SDL_EVENT_MOUSE_MOTION, .x = x, .y = y}};
  } else if (command == "pointer-down" || command == "pointer-up") {
    const bool down = command == "pointer-down";
    const auto type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    event = {.button = {.type = type, .button = SDL_BUTTON_LEFT, .down = down, .x = x, .y = y}};
  } else if (command == "pointer-wheel") {
    event = {.wheel = {.type = SDL_EVENT_MOUSE_WHEEL, .y = number(first), .mouse_x = x, .mouse_y = y}};
  } else if (command == "pointer-leave") {
    event.type = SDL_EVENT_WINDOW_MOUSE_LEAVE;
  } else {
    log(LogLevel::Warning, "Unknown simulator command: " + std::string(command));
    return;
  }
  SDL_PushEvent(&event);
}

folly::dynamic relaunchParameters(std::string_view json) {
  if (json.empty()) return folly::dynamic::object();
  try {
    return folly::parseJson(json);
  } catch (const folly::json::parse_error &) {
    return nullptr;
  } catch (const std::range_error &) {
    return nullptr;
  }
}

void runRelaunch(const SimulatorControl::Host &host, std::string_view json) {
  if (const auto parameters = relaunchParameters(json); parameters.isObject()) return host.relaunch(parameters);
  log(LogLevel::Warning, "The parameters of a relaunch are a JSON object, not: " + std::string(json));
}

void runCommand(const SimulatorControl::Host &host, std::string_view line) {
  const auto [command, arguments] = splitWord(line);
  if (command.starts_with("pointer-")) return runPointerCommand(command, arguments);
  if (command == "pause") return host.pause();
  if (command == "resume") return host.resume();
  if (command == "exit") return host.exit();
  if (command == "screenshot") return host.screenshot(std::string(arguments));
  if (command == "window") return host.window(arguments == "shown");
  if (command == "open-url") return host.openUrl(std::string(arguments));
  if (command == "text") return commitText(arguments);
  if (command == "compose") return compose(arguments);
  if (command == "keyboard") return sendKeyboardState(arguments);
  if (command == "relaunch") return runRelaunch(host, arguments);
  if (command.starts_with("key")) return runKeyCommand(command, arguments);
  log(LogLevel::Warning, "Unknown simulator command: " + std::string(line));
}

} // namespace

std::unique_ptr<SimulatorControl> SimulatorControl::open(Host host) {
  const char *path = std::getenv("RN_WEBOS_SIMULATOR_CONTROL");
  if (path == nullptr || *path == '\0') return nullptr;
  if (mkfifo(path, S_IRUSR | S_IWUSR) != 0 && errno != EEXIST) {
    log(LogLevel::Warning, std::string("Cannot make the simulator control FIFO ") + path);
    return nullptr;
  }
  // Read and write, so the FIFO never reports end of file between two writers.
  const int fifo = ::open(path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
  if (fifo < 0) {
    log(LogLevel::Warning, std::string("Cannot open the simulator control FIFO ") + path);
    return nullptr;
  }
  return std::unique_ptr<SimulatorControl>(
      new SimulatorControl(fifo, std::move(host)));
}

SimulatorControl::SimulatorControl(int fifo, Host host)
    : fifo_(fifo), host_(std::make_shared<Host>(std::move(host))), thread_([this] { run(); }) {}

// The FIFO stays open until the process ends: `rn-webos simulator` takes an app
// whose FIFO has no reader for one that is gone, and starts the next.
SimulatorControl::~SimulatorControl() {
  thread_.request_stop();
  waker_.wake();
  thread_.join();
}

void SimulatorControl::run() {
  std::string pending;
  std::array<char, 1024> buffer{};
  const auto stop = thread_.get_stop_token();
  while (!stop.stop_requested()) {
    std::array<pollfd, 2> fds{{{.fd = fifo_, .events = POLLIN, .revents = 0}, {.fd = waker_.descriptor(), .events = POLLIN, .revents = 0}}};
    if (poll(fds.data(), fds.size(), -1) < 0) continue;
    if ((fds[0].revents & POLLIN) == 0) continue;
    const auto count = read(fifo_, buffer.data(), buffer.size());
    if (count <= 0) continue;
    pending.append(buffer.data(), static_cast<std::size_t>(count));
    auto end = pending.find('\n');
    while (end != std::string::npos) {
      auto line = pending.substr(0, end);
      pending.erase(0, end + 1);
      end = pending.find('\n');
      if (line.empty()) continue;
      runOnMainThread([host = host_, line = std::move(line)] { runCommand(*host, line); });
    }
    if (pending.size() > kMaxLine) pending.clear();
  }
}

} // namespace rnwebos
