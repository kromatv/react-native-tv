#include "Control.h"

#include "Log.h"
#include "RemoteKeys.h"
#include "Screenshot.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <format>
#include <string_view>
#include <utility>

namespace rntizen::simulator {

namespace {

constexpr std::size_t kMaxLine = 65536;
constexpr std::chrono::milliseconds kPressLength{60};

using HostText = std::unique_ptr<char, decltype(&rn_tizen_string_free)>;

std::pair<std::string_view, std::string_view> splitWord(std::string_view text) {
  const auto space = text.find(' ');
  if (space == std::string_view::npos) return {text, {}};
  return {text.substr(0, space), text.substr(space + 1)};
}

void holdKey(std::string_view arguments) {
  const auto [name, length] = splitWord(arguments);
  int milliseconds = 0;
  std::from_chars(length.data(), length.data() + length.size(), milliseconds);
  pressKey(keysymFor(name), milliseconds > 0 ? std::chrono::milliseconds(milliseconds) : kPressLength);
}

void runKey(std::string_view command, std::string_view arguments) {
  if (command == "key-down") return sendKey(keysymFor(arguments), true);
  if (command == "key-up") return sendKey(keysymFor(arguments), false);
  if (command == "key-hold") return holdKey(arguments);
  pressKey(keysymFor(arguments), kPressLength);
}

void openUrl(rn_tizen_host *host, const std::string &url, bool fromTile) {
  rn_tizen_host_set_launched_from_tile(host, fromTile ? 1 : 0);
  rn_tizen_host_open_url(host, url.c_str());
}

void runVoice(rn_tizen_host *host, const std::string &json) {
  const HostText state(rn_tizen_host_voice_state(host), rn_tizen_string_free);
  const HostText context(rn_tizen_host_voice_context(host), rn_tizen_string_free);
  const bool handled = rn_tizen_host_voice_command(host, json.c_str()) != 0;
  logInfo(std::format(
      "Voice (simulator stub): app state {}, content context {}, {} {}",
      state.get(),
      context.get(),
      json,
      handled ? "handled" : "left to the TV"));
}

} // namespace

std::unique_ptr<Control> Control::open(const std::string &path, rn_tizen_host *host) {
  if (mkfifo(path.c_str(), S_IRUSR | S_IWUSR) != 0 && errno != EEXIST) {
    logWarning("Cannot make the simulator control FIFO " + path);
    return nullptr;
  }
  // Read and write, so the FIFO never reports end of file between two writers.
  const int fifo = ::open(path.c_str(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
  if (fifo < 0) {
    logWarning("Cannot open the simulator control FIFO " + path);
    return nullptr;
  }
  return std::unique_ptr<Control>(new Control(fifo, host));
}

Control::Control(int fifo, rn_tizen_host *host)
    : fifo_(fifo),
      host_(host),
      handler_(ecore_main_fd_handler_add(fifo, ECORE_FD_READ, onReadable, this, nullptr, nullptr)) {}

// The FIFO stays open until the process ends: `rn-tizen simulator` takes an app
// whose FIFO has no reader for one that is gone, and starts the next.
Control::~Control() {
  ecore_main_fd_handler_del(handler_);
}

Eina_Bool Control::onReadable(void *self, Ecore_Fd_Handler *) {
  auto &control = *static_cast<Control *>(self);
  std::array<char, 4096> buffer{};
  const auto count = read(control.fifo_, buffer.data(), buffer.size());
  if (count <= 0) return ECORE_CALLBACK_RENEW;
  control.pending_.append(buffer.data(), static_cast<std::size_t>(count));
  auto end = control.pending_.find('\n');
  while (end != std::string::npos) {
    const auto line = control.pending_.substr(0, end);
    control.pending_.erase(0, end + 1);
    if (!line.empty()) control.run(line);
    end = control.pending_.find('\n');
  }
  if (control.pending_.size() > kMaxLine) control.pending_.clear();
  return ECORE_CALLBACK_RENEW;
}

void Control::run(const std::string &line) {
  const auto [command, rest] = splitWord(line);
  const std::string arguments(rest);
  if (command == "pause") return rn_tizen_host_pause(host_);
  if (command == "resume") return rn_tizen_host_resume(host_);
  if (command == "exit") return ecore_main_loop_quit();
  if (command == "open-url") return openUrl(host_, arguments, false);
  if (command == "tile") return openUrl(host_, arguments, true);
  if (command == "voice") return runVoice(host_, arguments);
  if (command == "text") return typeText(arguments);
  if (command == "screenshot") return saveScreenshot(arguments);
  if (command == "window" && arguments == "shown") return static_cast<void>(window_.show());
  if (command == "window") return window_.hide();
  if (command.starts_with("key")) return runKey(command, rest);
  logWarning("Unknown simulator command: " + line);
}

} // namespace rntizen::simulator
