#include "InstallerSteps.h"

#include <windows.h>

#include <objbase.h>
#include <shellapi.h>

#include <string>
#include <utility>

namespace rnwebos {

namespace {

/// Waits for `process` to end, closes it, and returns its exit code.
DWORD exitCodeOf(HANDLE process) {
  DWORD code = ERROR_INSTALL_FAILURE;
  WaitForSingleObject(process, INFINITE);
  GetExitCodeProcess(process, &code);
  CloseHandle(process);
  return code;
}

InstallOutcome runSetup(const std::filesystem::path &program) {
  auto command = L"\"" + program.wstring() + L"\" /S /SETUP";
  STARTUPINFOW startup{.cb = sizeof(STARTUPINFOW)};
  PROCESS_INFORMATION process{};
  const auto directory = program.parent_path().wstring();
  if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, directory.c_str(), &startup, &process) == FALSE) {
    return InstallOutcome::Failed;
  }
  CloseHandle(process.hThread);
  return exitCodeOf(process.hProcess) == 0 ? InstallOutcome::Installed : InstallOutcome::Failed;
}

/// A package for every user of the computer, which only an administrator installs: Windows asks.
InstallOutcome runPackage(const std::filesystem::path &package) {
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
  if (!started) return error == ERROR_CANCELLED ? InstallOutcome::Refused : InstallOutcome::Failed;
  const auto code = exitCodeOf(request.hProcess);
  return code == ERROR_SUCCESS || code == ERROR_SUCCESS_REBOOT_REQUIRED ? InstallOutcome::Installed : InstallOutcome::Failed;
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

// The installer that waits for this program opens the app: in front, where the one in front lets it.
void followAnswer(InstallerAnswer answer, const std::filesystem::path & /*program*/) {
  if (answer == InstallerAnswer::Open) AllowSetForegroundWindow(ASFW_ANY);
}

} // namespace rnwebos
