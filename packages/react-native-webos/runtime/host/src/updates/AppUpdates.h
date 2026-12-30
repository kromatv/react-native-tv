#pragma once

#include "SemanticVersion.h"
#include "UpdateStore.h"

#include <chrono>
#include <filesystem>
#include <functional>
#include <optional>
#include <stop_token>
#include <string>
#include <thread>

namespace rnwebos {

/// Where the updates of an app come from, and what they are held to.
struct UpdateSource {
  /// The address of the feed.
  std::string feed;
  /// Whose signature an installer must carry.
  std::string publicKey;
  SemanticVersion installed;
};

/// What happens to the app once an update is installed.
enum class AfterInstall { Nothing, StartApp };

/// Starts an installer that goes on after the program ends; false when it did not start.
using StartInstaller = std::function<bool(const std::filesystem::path &installer, AfterInstall after)>;

/// Keeps an installed app up to date: looks for a newer release while the app
/// runs, downloads and checks it, and installs it once the app is closed.
/// Every method on the main thread.
class AppUpdates final {
 public:
  AppUpdates(UpdateSource source, std::filesystem::path directory, StartInstaller startInstaller);

  /// Starts the installer of an update that has waited since the app last ran,
  /// as after the computer was shut down, and returns true: the program then
  /// ends, and is started again. A version is tried this way once.
  bool installAtStart() const;

  /// Looks for updates from now on, on a thread of its own.
  void watch();

  /// Looks once, downloads what is newer, and returns how long to wait before
  /// the next look. A look that fails says why in the log.
  std::chrono::seconds look(const std::stop_token &stop) const;

  /// Stops looking. With `install`, starts the installer of an update that waits.
  void finish(bool install);

 private:
  void run(const std::stop_token &stop) const;

  const UpdateSource source_;
  const UpdateStore store_;
  const StartInstaller startInstaller_;
  std::jthread thread_;
};

/// Reads the feed of `source`, and downloads what it offers to `store` when
/// that is newer than the app and than what waits already. Returns its
/// version. Throws NetworkError, UpdateError or a file error.
std::optional<SemanticVersion> fetchUpdate(
    const UpdateSource &source, const UpdateStore &store, const std::stop_token &stop);

} // namespace rnwebos
