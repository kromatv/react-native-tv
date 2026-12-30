#include "UpdateInstaller.h"

#include "../logging/Log.h"
#include "../platform/AppBundle.h"

#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <format>
#include <string>
#include <system_error>

namespace rnwebos {

namespace fs = std::filesystem;

namespace {

fs::path bundleIn(const fs::path &directory) {
  std::error_code error;
  fs::directory_iterator entry(directory, error);
  while (!error && entry != fs::directory_iterator()) {
    if (entry->path().extension() == ".app" && fs::exists(entry->path() / "Contents/Info.plist", error)) return entry->path();
    entry.increment(error);
  }
  return {};
}

bool fail(std::string_view why) {
  log(LogLevel::Error, std::format("The update was not installed: {}", why));
  return false;
}

/// Puts the app in `archive` where `bundle` is, in one step: there is a whole app there at any moment.
bool replace(const fs::path &bundle, const fs::path &archive) {
  const BundleWorkshop workshop(bundle);
  if (workshop.path().empty()) return fail(std::format("cannot write beside {}: {}", bundle.string(), std::strerror(errno)));
  if (!runCommand({"/usr/bin/tar", "-xzf", archive.string(), "-C", workshop.path().string()})) return fail("it cannot be unpacked");
  const auto next = bundleIn(workshop.path());
  if (next.empty()) return fail("it holds no app");
  return replaceBundle(bundle, next) || fail(std::strerror(errno));
}

} // namespace

bool startUpdateInstaller(const fs::path &installer, AfterInstall after) {
  const auto bundle = bundleOfProgram();
  if (!replace(bundle, installer)) return false;
  return after == AfterInstall::Nothing || runCommand({"/usr/bin/open", "-n", bundle.string()});
}

bool canInstallUpdates() {
  const auto bundle = bundleOfProgram();
  return !bundle.empty() && access(bundle.parent_path().c_str(), W_OK) == 0 && access(bundle.c_str(), W_OK) == 0;
}

// The new app takes its place in an instant, and it is whole at any moment.
bool isSessionEnding() {
  return false;
}

} // namespace rnwebos
