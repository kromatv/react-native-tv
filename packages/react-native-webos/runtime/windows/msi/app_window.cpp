// The window of a package (.msi): the app itself, unpacked for that alone, which installs the package
// with no window of Windows' own. `runtime/windows/app/package.wxs` calls it before anything is installed.

#include <windows.h>

#include <msi.h>
#include <msiquery.h>
#include <shellapi.h>

#include <array>
#include <optional>
#include <string>
#include <string_view>

namespace {

// InstallerAnswer in runtime/host/src/installer/InstallerSteps.h.
constexpr DWORD kOpen = 0;
constexpr DWORD kClose = 3;

std::wstring property(MSIHANDLE installation, const wchar_t *name) {
  std::array<wchar_t, 1> none{};
  DWORD length = 0;
  if (MsiGetPropertyW(installation, name, none.data(), &length) != ERROR_MORE_DATA) return {};
  std::wstring value(++length, L'\0');
  if (MsiGetPropertyW(installation, name, value.data(), &length) != ERROR_SUCCESS) return {};
  value.resize(length);
  return value;
}

bool isOfWindowsInstaller(HWND window) {
  DWORD id = 0;
  GetWindowThreadProcessId(window, &id);
  const auto process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id);
  std::array<wchar_t, MAX_PATH> path{};
  DWORD length = MAX_PATH;
  QueryFullProcessImageNameW(process, 0, path.data(), &length);
  CloseHandle(process);
  return std::wstring_view(path.data(), length).ends_with(L"\\msiexec.exe");
}

/// Windows Installer's own window, which waits behind the app's and would ask to be looked at.
HWND installerWindow(const std::wstring &title) {
  HWND window = nullptr;
  while ((window = FindWindowExW(nullptr, window, nullptr, title.c_str())) != nullptr) {
    if (IsWindowVisible(window) != FALSE && isOfWindowsInstaller(window)) return window;
  }
  return nullptr;
}

std::optional<DWORD> run(std::wstring command) {
  STARTUPINFOW startup{};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION process{};
  if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process) == FALSE) {
    return std::nullopt;
  }
  DWORD code = 1;
  WaitForSingleObject(process.hProcess, INFINITE);
  GetExitCodeProcess(process.hProcess, &code);
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
  return code;
}

std::wstring newDirectory() {
  std::array<wchar_t, MAX_PATH + 1> parent{};
  GetTempPathW(MAX_PATH, parent.data());
  auto directory = std::wstring(parent.data()) + L"app-window-" + std::to_wstring(GetCurrentProcessId());
  return CreateDirectoryW(directory.c_str(), nullptr) != FALSE ? directory : std::wstring();
}

void removeDirectory(std::wstring directory) {
  directory.push_back(L'\0');
  SHFILEOPSTRUCTW removal{};
  removal.wFunc = FO_DELETE;
  removal.pFrom = directory.c_str();
  removal.fFlags = FOF_NO_UI;
  SHFileOperationW(&removal);
}

/// Shows the app's window and returns its answer, or nothing where the package could not be unpacked.
std::optional<DWORD> answerOf(const std::wstring &package, const std::wstring &program) {
  const auto directory = newDirectory();
  if (directory.empty()) return std::nullopt;
  const auto unpacked = run(L"msiexec.exe /a \"" + package + L"\" /qn TARGETDIR=\"" + directory + L"\"");
  const auto answer = unpacked == ERROR_SUCCESS ? run(L"\"" + directory + L"\\" + program + L"\" --setup \"" + package + L"\"") : std::nullopt;
  removeDirectory(directory);
  return answer;
}

} // namespace

/// The answer of the app's window: the installation ends here, as the window did it. With no answer it goes
/// on in a window of Windows'.
extern "C" __declspec(dllexport) UINT __stdcall ShowAppWindow(MSIHANDLE installation) {
  const auto program = property(installation, L"APPPROGRAM");
  const auto window = installerWindow(property(installation, L"ProductName"));
  ShowWindow(window, SW_HIDE);
  const auto answer = answerOf(property(installation, L"OriginalDatabase"), program);
  if (answer == kOpen) {
    const auto folder = property(installation, L"ProgramFiles64Folder");
    ShellExecuteW(nullptr, nullptr, (folder + program).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
  }
  if (answer == kOpen || answer == kClose) return ERROR_NO_MORE_ITEMS;
  ShowWindow(window, SW_SHOW);
  return ERROR_SUCCESS;
}
