#include "ComputerStart.h"

#include "../HostConfig.h"
#include "../logging/Log.h"
#include "../logging/LogFile.h"
#include "../updates/AppUpdates.h"
#include "../updates/UpdateInstaller.h"
#include "AppPaths.h"
#include "ProgramPlaces.h"

#define SDL_MAIN_HANDLED
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_messagebox.h>

#include <windows.h>

#include <filesystem>
#include <memory>
#include <string>

namespace rnwebos {

namespace fs = std::filesystem;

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

fs::path directoryOfApp() {
  return fs::path(appPaths().data).parent_path().parent_path();
}

std::unique_ptr<AppUpdates> &running() {
  static std::unique_ptr<AppUpdates> updates;
  return updates;
}

/// A program that no installer put where it is stays as it is.
std::unique_ptr<AppUpdates> updatesOf(const HostConfig &config) {
  if (std::error_code error; !config.updates || !fs::exists(executableDirectory() / "uninstall.exe", error)) return nullptr;
  const auto version = SemanticVersion::parse(config.updates->version);
  if (!version) {
    log(LogLevel::Warning, "No updates: " + config.updates->version + " is not a version such as 1.2.3");
    return nullptr;
  }
  return std::make_unique<AppUpdates>(
      UpdateSource{.feed = config.updates->feed, .publicKey = config.updates->publicKey, .installed = *version},
      directoryOfApp() / "updates", startUpdateInstaller);
}

} // namespace

bool startOnComputer(std::string_view resourceDir) {
  const auto config = loadHostConfig(std::string(resourceDir));
  const auto id = wide(config.packageId);
  if (!isFirstCopy(id)) {
    bringToFront(id);
    return false;
  }
  keepLogsIn(directoryOfApp() / "logs");
  auto &updates = running();
  updates = updatesOf(config);
  if (updates && updates->installAtStart()) return false;
  if (updates) updates->watch();
  SDL_RegisterApp(config.packageId.c_str(), CS_OWNDC, nullptr);
  // The volume mixer shows it.
  if (config.window) SDL_SetHint(SDL_HINT_APP_NAME, config.window->title.c_str());
  return true;
}

void endOnComputer() {
  if (const auto &updates = running()) updates->finish(!isSessionEnding());
}

void tellStartFailed(std::string_view reason) {
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The app could not start", std::string(reason).c_str(), nullptr);
}

} // namespace rnwebos
