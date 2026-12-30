#include "UpdateInstaller.h"

#include <windows.h>

#include <string>

namespace rnwebos {

bool startUpdateInstaller(const std::filesystem::path &installer, AfterInstall after) {
  auto command = L"\"" + installer.wstring() + L"\" /S";
  if (after == AfterInstall::StartApp) command += L" /R";
  STARTUPINFOW startup{.cb = sizeof(STARTUPINFOW)};
  PROCESS_INFORMATION process{};
  const auto directory = installer.parent_path().wstring();
  if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, directory.c_str(), &startup, &process) == FALSE) {
    return false;
  }
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
  return true;
}

bool isSessionEnding() {
  return GetSystemMetrics(SM_SHUTTINGDOWN) != 0;
}

} // namespace rnwebos
