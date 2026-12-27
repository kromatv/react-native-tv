#include "TerminationSignals.h"

#include <windows.h>

#include <atomic>
#include <utility>

namespace rnwebos {

namespace {

std::function<void()> &terminate() {
  static std::function<void()> callback;
  return callback;
}

BOOL WINAPI onConsoleEvent(DWORD) {
  static std::atomic asked{false};
  if (asked.exchange(true)) return FALSE;
  terminate()();
  return TRUE;
}

} // namespace

void blockTerminationSignals() {
  // Windows runs the handler on a thread of its own.
}

void watchTerminationSignals(std::function<void()> onTerminate) {
  terminate() = std::move(onTerminate);
  SetConsoleCtrlHandler(onConsoleEvent, TRUE);
}

} // namespace rnwebos
