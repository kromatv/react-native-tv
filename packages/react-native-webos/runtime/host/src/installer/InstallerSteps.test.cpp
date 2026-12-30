#include "InstallerSteps.h"

#include <doctest/doctest.h>

#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;

struct Script {
  Script() = default;
  ~Script() {
    fs::remove(path);
  }
  Script(const Script &) = delete;
  Script &operator=(const Script &) = delete;

  InstallOutcome outcomeOf(const std::string &body) const {
    std::ofstream(path) << "#!/bin/sh\n" << body << "\n";
    fs::permissions(path, fs::perms::owner_all);
    return install(path);
  }

  const fs::path path{fs::temp_directory_path() / ("rn-webos-install-" + std::to_string(getpid()) + ".sh")};
};

} // namespace

TEST_CASE_FIXTURE(Script, "install runs the script with no window, and reads its exit code") {
  CHECK(outcomeOf("[ \"$1\" = --quiet ]") == InstallOutcome::Installed);
  CHECK(outcomeOf("exit 10") == InstallOutcome::AddedToSteam);
  CHECK(outcomeOf("exit 11") == InstallOutcome::MissingInSteam);
  CHECK(outcomeOf("exit 1") == InstallOutcome::Failed);
  CHECK(outcomeOf("kill -9 $$") == InstallOutcome::Failed);
}

TEST_CASE("install fails where there is no script") {
  CHECK(install("/nowhere/install.sh") == InstallOutcome::Failed);
}

} // namespace rnwebos
