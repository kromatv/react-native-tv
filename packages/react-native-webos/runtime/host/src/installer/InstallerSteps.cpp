#include "InstallerSteps.h"

#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <string>

namespace rnwebos {

namespace {

// The exit codes of runtime/linux/app/install.sh.
constexpr int kInstalled = 0;
constexpr int kAddedToSteam = 10;
constexpr int kMissingInSteam = 11;

InstallOutcome outcomeOf(int code) {
  switch (code) {
    case kInstalled:
      return InstallOutcome::Installed;
    case kAddedToSteam:
      return InstallOutcome::AddedToSteam;
    case kMissingInSteam:
      return InstallOutcome::MissingInSteam;
    default:
      return InstallOutcome::Failed;
  }
}

} // namespace

InstallOutcome install(const std::filesystem::path &program) {
  auto path = program.string();
  std::string quiet = "--quiet";
  const std::array<char *, 3> arguments{path.data(), quiet.data(), nullptr};
  pid_t child = 0;
  if (posix_spawn(&child, path.c_str(), nullptr, nullptr, arguments.data(), environ) != 0) return InstallOutcome::Failed;
  int status = 0;
  while (waitpid(child, &status, 0) < 0) {
    if (errno != EINTR) return InstallOutcome::Failed;
  }
  return WIFEXITED(status) ? outcomeOf(WEXITSTATUS(status)) : InstallOutcome::Failed;
}

bool canOpenOnce() {
  return true;
}

std::optional<std::filesystem::path> downloadedApp(std::span<char *const> /*arguments*/) {
  return std::nullopt;
}

void followAnswer(InstallerAnswer /*answer*/, const std::filesystem::path & /*program*/) {
  // runtime/linux/app/AppRun does.
}

} // namespace rnwebos
