#pragma once

#include <filesystem>
#include <optional>
#include <span>

namespace rnwebos {

/// What its owner answered in the installer's window. The values are exit codes
/// that runtime/windows/app/installer.nsi and runtime/linux/app/AppRun read;
/// 1 is a window that never opened.
enum class InstallerAnswer { Open = 0, Close = 3, OpenOnce = 4 };

/// How an installation went.
enum class InstallOutcome {
  Installed,
  /// In Steam's library too.
  AddedToSteam,
  /// Steam is there, and did not take it.
  MissingInSteam,
  /// The owner of the computer did not allow it.
  Refused,
  Failed,
};

/// Installs the app with `program`, with no window of its own, and waits for
/// the end. Any thread but the main one.
InstallOutcome install(const std::filesystem::path &program);

/// Whether the app also runs from where it is, with nothing installed.
bool canOpenOnce();

/// The app itself when it was opened from where a Mac keeps what is
/// downloaded, a disk image included. Null elsewhere, where a script decides.
std::optional<std::filesystem::path> downloadedApp(std::span<char *const> arguments);

/// Opens what `answer` asks for, where whoever started this program does not, and waits until it is there.
/// `app` is where `program` puts the app, when whoever started this program said so. Any thread but the main one.
void followAnswer(InstallerAnswer answer, const std::filesystem::path &program, const std::filesystem::path &app);

} // namespace rnwebos
