#pragma once

#include "ControlChannel.h"
#include "ScreenWindow.h"

#include <react-native-tizen/react-native-tizen.h>

#include <memory>
#include <string>

namespace rntizen::simulator {

/// Runs the commands `rn-tizen simulator` writes to the app's channel, one a
/// line. Main thread only.
///
/// - `pause`, `resume`, `exit`
/// - `open-url <url>`, `tile <url>` as a Smart Hub tile press, `voice <json>`
/// - `key <name>`, `key-hold <name> <milliseconds>`, `key-down <name>`, `key-up <name>`
/// - `text <text>`
/// - `screenshot <file.png>`
/// - `window shown`, `window hidden`
class Control final {
 public:
  /// Logs a message when the channel cannot be made at `path`.
  Control(const std::string &path, rn_tizen_host *host);

  Control(const Control &) = delete;
  Control &operator=(const Control &) = delete;

 private:
  void run(const std::string &line);

  rn_tizen_host *const host_;
  ScreenWindow window_;
  const std::unique_ptr<ControlChannel> channel_;
};

} // namespace rntizen::simulator
