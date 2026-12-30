#include "UpdateInstaller.h"

#include "../logging/Log.h"
#include "../platform/ProgramPlaces.h"

#include <crt_externs.h>
#include <spawn.h>
#include <sys/stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <format>
#include <string>
#include <system_error>
#include <vector>

namespace rnwebos {

namespace fs = std::filesystem;

namespace {

/// The `.app` this program runs in, or empty.
fs::path bundleOfProgram() {
  const auto bundle = executableDirectory().parent_path().parent_path();
  return bundle.extension() == ".app" ? bundle : fs::path();
}

bool run(std::vector<std::string> command) {
  std::vector<char *> arguments;
  for (auto &argument : command) arguments.push_back(argument.data());
  arguments.push_back(nullptr);
  pid_t child = 0;
  if (posix_spawn(&child, arguments.front(), nullptr, nullptr, arguments.data(), *_NSGetEnviron()) != 0) return false;
  int status = 0;
  while (waitpid(child, &status, 0) < 0) {
    if (errno != EINTR) return false;
  }
  return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

/// A directory of its own beside the app, so on its volume, gone with this.
class Workshop {
 public:
  explicit Workshop(const fs::path &bundle) {
    auto pattern = (bundle.parent_path() / ".update-XXXXXX").string();
    if (mkdtemp(pattern.data()) != nullptr) path_ = pattern;
  }
  ~Workshop() {
    std::error_code error;
    if (!path_.empty()) fs::remove_all(path_, error);
  }

  Workshop(const Workshop &) = delete;
  Workshop &operator=(const Workshop &) = delete;

  const fs::path &path() const { return path_; }

 private:
  fs::path path_;
};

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
  const Workshop workshop(bundle);
  if (workshop.path().empty()) return fail(std::format("cannot write beside {}: {}", bundle.string(), std::strerror(errno)));
  if (!run({"/usr/bin/tar", "-xzf", archive.string(), "-C", workshop.path().string()})) return fail("it cannot be unpacked");
  const auto next = bundleIn(workshop.path());
  if (next.empty()) return fail("it holds no app");
  if (renamex_np(next.c_str(), bundle.c_str(), RENAME_SWAP) != 0) return fail(std::strerror(errno));
  return true;
}

} // namespace

bool startUpdateInstaller(const fs::path &installer, AfterInstall after) {
  const auto bundle = bundleOfProgram();
  if (!replace(bundle, installer)) return false;
  return after == AfterInstall::Nothing || run({"/usr/bin/open", "-n", bundle.string()});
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
