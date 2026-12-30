#include "ConfiguredUpdates.h"

#include "../logging/Log.h"
#include "AppUpdates.h"
#include "UpdateInstaller.h"

#include <format>
#include <memory>

namespace rnwebos {

namespace {

std::unique_ptr<AppUpdates> &running() {
  static std::unique_ptr<AppUpdates> updates;
  return updates;
}

std::unique_ptr<AppUpdates> updatesOf(const HostConfig &config, const std::filesystem::path &directory) {
  if (!config.updates || !canInstallUpdates()) return nullptr;
  const auto version = SemanticVersion::parse(config.updates->version);
  if (!version) {
    log(LogLevel::Warning, std::format("No updates: {} is not a version such as 1.2.3", config.updates->version));
    return nullptr;
  }
  return std::make_unique<AppUpdates>(
      UpdateSource{.feed = config.updates->feed, .publicKey = config.updates->publicKey, .installed = *version},
      directory,
      startUpdateInstaller);
}

} // namespace

bool startUpdates(const HostConfig &config, const std::filesystem::path &directory) {
  auto &updates = running();
  updates = updatesOf(config, directory);
  if (updates == nullptr) return false;
  if (updates->installAtStart()) return true;
  updates->watch();
  return false;
}

void finishUpdates() {
  if (const auto &updates = running()) updates->finish(!isSessionEnding());
}

} // namespace rnwebos
