#include "ComputerStart.h"

#include "../HostConfig.h"
#include "../logging/LogFile.h"
#include "AppPaths.h"

#define SDL_MAIN_HANDLED
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_messagebox.h>

#include <windows.h>

#include <filesystem>

namespace rnwebos {

namespace {

std::wstring wide(const std::string &text) {
  std::wstring converted(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0)), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, converted.data(), static_cast<int>(converted.size()));
  converted.resize(converted.size() - 1);
  return converted;
}

/// Held for as long as the program runs, so the next one started finds it.
bool isFirstCopy(const std::wstring &id) {
  CreateMutexW(nullptr, FALSE, (L"Local\\" + id).c_str());
  return GetLastError() != ERROR_ALREADY_EXISTS;
}

void bringToFront(const std::wstring &windowClass) {
  const auto window = FindWindowW(windowClass.c_str(), nullptr);
  if (window == nullptr) return;
  if (IsIconic(window)) ShowWindow(window, SW_RESTORE);
  SetForegroundWindow(window);
}

} // namespace

bool startOnComputer(const std::string &resourceDir) {
  const auto config = loadHostConfig(resourceDir);
  const auto id = wide(config.packageId);
  if (!isFirstCopy(id)) {
    bringToFront(id);
    return false;
  }
  keepLogsIn(std::filesystem::path(appPaths().data).parent_path().parent_path() / "logs");
  SDL_RegisterApp(config.packageId.c_str(), CS_OWNDC, nullptr);
  // The volume mixer shows it.
  if (config.window) SDL_SetHint(SDL_HINT_APP_NAME, config.window->title.c_str());
  return true;
}

void tellStartFailed(const std::string &reason) {
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The app could not start", reason.c_str(), nullptr);
}

} // namespace rnwebos
