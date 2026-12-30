#include "InstallerSteps.h"

#include <windows.h>

#include <objbase.h>
#include <shellapi.h>

#include <string>

namespace rnwebos {

namespace {

constexpr DWORD kLook = 50;
constexpr DWORD kLongestOpening = 10'000;

/// Starts `command`, whose program is in `directory`. Null when it cannot.
HANDLE started(std::wstring command, const std::filesystem::path &directory) {
  STARTUPINFOW startup{.cb = sizeof(STARTUPINFOW)};
  PROCESS_INFORMATION process{};
  if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, directory.c_str(), &startup, &process) == FALSE) {
    return nullptr;
  }
  CloseHandle(process.hThread);
  return process.hProcess;
}

bool isInFront() {
  DWORD id = 0;
  GetWindowThreadProcessId(GetForegroundWindow(), &id);
  return id == GetCurrentProcessId();
}

/// Waits for `process` to end, closes it, and returns its exit code.
DWORD exitCodeOf(HANDLE process) {
  DWORD code = ERROR_INSTALL_FAILURE;
  WaitForSingleObject(process, INFINITE);
  GetExitCodeProcess(process, &code);
  CloseHandle(process);
  return code;
}

InstallOutcome runSetup(const std::filesystem::path &program) {
  const auto process = started(L"\"" + program.wstring() + L"\" /S /SETUP", program.parent_path());
  return process != nullptr && exitCodeOf(process) == 0 ? InstallOutcome::Installed : InstallOutcome::Failed;
}

/// A package for every user of the computer, which only an administrator installs: Windows asks.
InstallOutcome runPackage(const std::filesystem::path &package) {
  using enum InstallOutcome;
  const auto parameters = L"/i \"" + package.wstring() + L"\" /qn /norestart";
  SHELLEXECUTEINFOW request{};
  request.cbSize = sizeof(request);
  request.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
  request.lpVerb = L"runas";
  request.lpFile = L"msiexec.exe";
  request.lpParameters = parameters.c_str();
  const bool hasCom = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE));
  const bool started = ShellExecuteExW(&request) != FALSE && request.hProcess != nullptr;
  const auto error = GetLastError();
  if (hasCom) CoUninitialize();
  if (!started) return error == ERROR_CANCELLED ? Refused : Failed;
  const auto code = exitCodeOf(request.hProcess);
  return code == ERROR_SUCCESS || code == ERROR_SUCCESS_REBOOT_REQUIRED ? Installed : Failed;
}

} // namespace

InstallOutcome install(const std::filesystem::path &program) {
  return program.extension() == L".msi" ? runPackage(program) : runSetup(program);
}

// It runs from where the installer unpacked it, which is gone after the window.
bool canOpenOnce() {
  return false;
}

std::optional<std::filesystem::path> downloadedApp(std::span<char *const> /*arguments*/) {
  return std::nullopt;
}

// Only the window in front puts another in front: it opens the app itself, and stays until the app is there.
void followAnswer(InstallerAnswer answer, const std::filesystem::path & /*program*/, const std::filesystem::path &app) {
  if (answer != InstallerAnswer::Open) return;
  const auto process = started(L"\"" + app.wstring() + L"\"", app.parent_path());
  if (process == nullptr) return;
  AllowSetForegroundWindow(GetProcessId(process));
  for (DWORD waited = 0; waited < kLongestOpening && isInFront(); waited += kLook) {
    if (WaitForSingleObject(process, kLook) == WAIT_OBJECT_0) break;
  }
  CloseHandle(process);
}

} // namespace rnwebos
