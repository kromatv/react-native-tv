#pragma once

#include "../HostConfig.h"
#include "InstallerSteps.h"

#include <filesystem>
#include <memory>
#include <span>
#include <thread>

namespace rnwebos {

/// One run of the program as the installer of its app: the app's own component
/// for it, in a small window with no borders, and not the app. `--setup PROGRAM`
/// asks for it, with `--app FILE` for where PROGRAM puts the app. Whoever started
/// the program reads its owner's answer in the exit code. Main thread only.
class InstallerRun final {
 public:
  /// Turns `config` into the installer's when `arguments` ask for it, or when
  /// a Mac's app was opened from where it was downloaded. Null for the app itself.
  static std::unique_ptr<InstallerRun> start(HostConfig &config, std::span<char *const> arguments);

  explicit InstallerRun(std::filesystem::path program, std::filesystem::path app = {});
  ~InstallerRun();

  InstallerRun(const InstallerRun &) = delete;
  InstallerRun &operator=(const InstallerRun &) = delete;

  /// The one that runs, else null.
  static InstallerRun *current();

  /// What installs the app with no window.
  const std::filesystem::path &program() const;

  /// Does what is answered, then closes the window. Only the first answer counts.
  void answer(InstallerAnswer answer);

  /// The program's exit code.
  int exitCode() const;

 private:
  const std::filesystem::path program_;
  const std::filesystem::path app_;
  InstallerAnswer answer_{InstallerAnswer::Close};
  std::jthread following_;
};

} // namespace rnwebos
