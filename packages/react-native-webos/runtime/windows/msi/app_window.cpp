// The window of a package (.msi): the app itself, unpacked for that alone, which installs the package
// with no window of Windows' own. `runtime/windows/app/package.wxs` calls it before anything is installed.

#include <windows.h>

#include <msi.h>
#include <msiquery.h>
#include <shellapi.h>

#include <optional>
#include <string>
#include <utility>

namespace {

// InstallerAnswer in runtime/host/src/installer/InstallerSteps.h.
constexpr DWORD kOpen = 0;
constexpr DWORD kClose = 3;

std::wstring property(MSIHANDLE installation, const wchar_t *name) {
  wchar_t none[1] = L"";
  DWORD length = 0;
  if (MsiGetPropertyW(installation, name, none, &length) != ERROR_MORE_DATA) return {};
  std::wstring value(++length, L'\0');
  if (MsiGetPropertyW(installation, name, value.data(), &length) != ERROR_SUCCESS) return {};
  value.resize(length);
  return value;
}

/// Windows Installer's own window, which waits behind the app's and would ask to be looked at.
struct InstallerWindow {
  std::wstring title;
  HWND handle = nullptr;
};

bool isOfWindowsInstaller(HWND window) {
  DWORD id = 0;
  GetWindowThreadProcessId(window, &id);
  const auto process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id);
  wchar_t path[MAX_PATH] = L"";
  DWORD length = MAX_PATH;
  QueryFullProcessImageNameW(process, 0, path, &length);
  CloseHandle(process);
  return std::wstring(path).ends_with(L"\\msiexec.exe");
}

BOOL CALLBACK takeInstallerWindow(HWND window, LPARAM found) {
  auto &wanted = *reinterpret_cast<InstallerWindow *>(found);
  wchar_t title[256] = L"";
  GetWindowTextW(window, title, 256);
  if (IsWindowVisible(window) == FALSE || wanted.title != title || !isOfWindowsInstaller(window)) return TRUE;
  wanted.handle = window;
  return FALSE;
}

HWND installerWindow(std::wstring title) {
  InstallerWindow wanted{.title = std::move(title)};
  EnumWindows(takeInstallerWindow, reinterpret_cast<LPARAM>(&wanted));
  return wanted.handle;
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
  wchar_t parent[MAX_PATH + 1] = L"";
  GetTempPathW(MAX_PATH, parent);
  auto directory = std::wstring(parent) + L"app-window-" + std::to_wstring(GetCurrentProcessId());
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
