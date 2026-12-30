#pragma once

#include "../HostConfig.h"
#include "InstallerSteps.h"

#include <filesystem>
#include <memory>
#include <optional>
#include <span>

namespace rnwebos {

/// What `arguments` ask this program to install the app with, as in `--setup PROGRAM`.
std::optional<std::filesystem::path> installerIn(std::span<char *const> arguments);

/// One run of the program as the installer of its app: the app's own component
/// for it, in a small window with no borders, and not the app. Whoever started
/// the program reads its owner's answer in the exit code. Main thread only.
class InstallerRun final {
 public:
  /// Turns `config` into the installer's when `arguments` ask for it, or when
  /// a Mac's app was opened from where it was downloaded. Null for the app itself.
  static std::unique_ptr<InstallerRun> start(HostConfig &config, std::span<char *const> arguments);

  explicit InstallerRun(std::filesystem::path program);
  ~InstallerRun();

  InstallerRun(const InstallerRun &) = delete;
  InstallerRun &operator=(const InstallerRun &) = delete;

  /// The one that runs, else null.
  static InstallerRun *current();

  /// What installs the app with no window.
  const std::filesystem::path &program() const;

  /// Closes the window with `answer`.
  void answer(InstallerAnswer answer);

  /// Does what was answered once the window is gone, and returns the program's exit code.
  int finish() const;

 private:
  const std::filesystem::path program_;
  InstallerAnswer answer_{InstallerAnswer::Close};
};

} // namespace rnwebos
