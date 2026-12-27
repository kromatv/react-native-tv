#pragma once

#include "../threading/ThreadWaker.h"

#include <folly/dynamic.h>

#include <functional>
#include <memory>
#include <string>
#include <thread>

namespace rnwebos {

/// What `rn-webos simulator` tells a running app, read from the FIFO it makes
/// at `RN_WEBOS_SIMULATOR_CONTROL`, one command per line: `pause`, `resume`,
/// `exit`, `screenshot <file>` (the screen as a PNG), `window shown` or
/// `window hidden` (the screen in a window of this computer), `open-url <url>`, `relaunch <json>` with the parameters of a launch
/// of the running app, `key <name>`, `key-down <name>`, `key-up <name>` or
/// `key-hold <name> <milliseconds>` for the remote (the name after `Shift+`
/// for a keyboard's key with Shift down), and `pointer-move <x> <y>` (window
/// pixels), `pointer-down`, `pointer-up`, `pointer-wheel <notches>` and
/// `pointer-leave` for its pointer. Each becomes the SDL event the TV would
/// send, so it takes the same path as on a TV. The TV's on-screen keyboard,
/// which a computer has none of, is played by `text <UTF-8 text>` (the keyboard
/// commits that text), `compose <UTF-8 text>` (it shows that text as its
/// composition; no text ends the composition) and `keyboard shown` or
/// `keyboard hidden`, each as the SDL event the keyboard would cause.
/// Simulator builds only.
class SimulatorControl final {
 public:
  struct Host {
    std::function<void()> pause;
    std::function<void()> resume;
    std::function<void()> exit;
    std::function<void(const std::string &path)> screenshot;
    std::function<void(bool shown)> window;
    std::function<void(const std::string &url)> openUrl;
    std::function<void(const folly::dynamic &parameters)> relaunch;
  };

  /// Makes the FIFO and starts reading it; null when the environment names none or it cannot be made.
  static std::unique_ptr<SimulatorControl> open(Host host);
  ~SimulatorControl();

  SimulatorControl(const SimulatorControl &) = delete;
  SimulatorControl &operator=(const SimulatorControl &) = delete;

 private:
  SimulatorControl(int fifo, Host host);
  void run();

  const int fifo_;
  const ThreadWaker waker_;
  const std::shared_ptr<Host> host_;
  std::jthread thread_;
};

} // namespace rnwebos
