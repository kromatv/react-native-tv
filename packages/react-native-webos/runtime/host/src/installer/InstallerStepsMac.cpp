#include "InstallerSteps.h"

#include "../logging/Log.h"
#include "../platform/AppBundle.h"

#include <AppKit/AppKit.h>

#include <sys/statvfs.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <format>
#include <string_view>
#include <system_error>

namespace rnwebos {

namespace fs = std::filesystem;

namespace {

constexpr std::string_view kAsItIs = "--as-it-is";

fs::path homeDirectory() {
  return NSHomeDirectory().fileSystemRepresentation;
}

/// A disk image is read-only, and so is what macOS runs an app from until its owner moves it.
bool isOnReadOnlyVolume(const fs::path &bundle) {
  struct statvfs volume{};
  return statvfs(bundle.c_str(), &volume) == 0 && (volume.f_flag & ST_RDONLY) != 0;
}

bool isWhereItWasDownloaded(const fs::path &bundle) {
  return isOnReadOnlyVolume(bundle) || bundle.string().starts_with((homeDirectory() / "Downloads/").string());
}

/// Where the app goes: for every user of the Mac when this one may put it there, else for this one.
fs::path installedBundle(const fs::path &bundle) {
  const fs::path everyone = "/Applications";
  if (access(everyone.c_str(), W_OK) == 0) return everyone / bundle.filename();
  std::error_code error;
  const auto own = homeDirectory() / "Applications";
  fs::create_directories(own, error);
  return own / bundle.filename();
}

/// The app of an earlier version would keep its window over the new one.
void closeOtherCopies() {
  NSRunningApplication *self = NSRunningApplication.currentApplication;
  for (NSRunningApplication *copy in [NSRunningApplication runningApplicationsWithBundleIdentifier:self.bundleIdentifier]) {
    if (copy.processIdentifier != self.processIdentifier) [copy terminate];
  }
}

InstallOutcome fail(std::string_view why) {
  log(LogLevel::Error, std::format("The app was not installed: {}", why));
  return InstallOutcome::Failed;
}

} // namespace

InstallOutcome install(const fs::path &program) {
  @autoreleasepool {
    const auto installed = installedBundle(program);
    const BundleWorkshop workshop(installed);
    if (workshop.path().empty()) return fail(std::format("cannot write beside {}: {}", installed.string(), std::strerror(errno)));
    const auto copy = workshop.path() / installed.filename();
    // Its owner let the app open already: the copy is not one more download to ask about.
    if (!runCommand({"/usr/bin/ditto", "--noqtn", program.string(), copy.string()})) return fail("it cannot be copied");
    closeOtherCopies();
    if (!replaceBundle(installed, copy)) return fail(std::strerror(errno));
    return InstallOutcome::Installed;
  }
}

bool canOpenOnce() {
  return true;
}

std::optional<fs::path> downloadedApp(std::span<char *const> arguments) {
  if (std::ranges::any_of(arguments, [](const char *argument) { return argument == kAsItIs; })) return std::nullopt;
  @autoreleasepool {
    auto bundle = bundleOfProgram();
    if (bundle.empty() || !isWhereItWasDownloaded(bundle)) return std::nullopt;
    return bundle;
  }
}

void followAnswer(InstallerAnswer answer, const fs::path &program, const fs::path & /*app*/) {
  @autoreleasepool {
    if (answer == InstallerAnswer::Open) runCommand({"/usr/bin/open", "-n", installedBundle(program).string()});
    if (answer == InstallerAnswer::OpenOnce) runCommand({"/usr/bin/open", "-n", program.string(), "--args", std::string(kAsItIs)});
  }
}

} // namespace rnwebos
