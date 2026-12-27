#pragma once

#include "ScreenWindow.h"

#include <react-native-tizen/react-native-tizen.h>

#include <Ecore.h>

#include <memory>
#include <string>

namespace rntizen::simulator {

/// Runs the commands `rn-tizen simulator` writes to a FIFO, one a line. The
/// FIFO is there while the app runs. Main thread only.
///
/// - `pause`, `resume`, `exit`
/// - `open-url <url>`, `tile <url>` as a Smart Hub tile press, `voice <json>`
/// - `key <name>`, `key-hold <name> <milliseconds>`, `key-down <name>`, `key-up <name>`
/// - `text <text>`
/// - `screenshot <file.png>`
/// - `window shown`, `window hidden`
class Control final {
 public:
  /// Null, with a message in the log, when the FIFO cannot be made at `path`.
  static std::unique_ptr<Control> open(const std::string &path, rn_tizen_host *host);
  ~Control();

  Control(const Control &) = delete;
  Control &operator=(const Control &) = delete;

 private:
  Control(int fifo, rn_tizen_host *host);

  static Eina_Bool onReadable(void *self, Ecore_Fd_Handler *handler);
  void run(const std::string &line);

  const int fifo_;
  rn_tizen_host *const host_;
  Ecore_Fd_Handler *const handler_;
  std::string pending_;
  ScreenWindow window_;
};

} // namespace rntizen::simulator
