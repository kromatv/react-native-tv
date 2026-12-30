#include "InstallerRun.h"

#include "../mounting/LogicalScreen.h"

#include <doctest/doctest.h>

#include <array>
#include <string>

namespace rnwebos {

namespace {

struct SetupArguments {
  std::string program{"/tmp/app"};
  std::string setup{"--setup"};
  std::string script{"/tmp/install.sh"};
  std::array<char *, 3> all{program.data(), setup.data(), script.data()};
};

HostConfig configWithInstaller() {
  return {
      .appKey = "main",
      .window = WindowConfig{.title = "Demo", .size = {.width = 1280, .height = 800}, .minimum = {.width = 960, .height = 600}},
      .installer = InstallerConfig{.appKey = "setup", .size = {.width = 880, .height = 560}},
      .updates = UpdatesConfig{.feed = "https://example.com/latest.json"},
      .development = false,
  };
}

} // namespace

TEST_CASE_FIXTURE(SetupArguments, "InstallerRun turns the app into its own installer") {
  auto config = configWithInstaller();

  const auto run = InstallerRun::start(config, all);

  REQUIRE(run != nullptr);
  CHECK(run->program() == script);
  CHECK(InstallerRun::current() == run.get());
  CHECK(config.appKey == "setup");
  CHECK(config.window->title == "Demo");
  CHECK(config.window->size == PixelSize{.width = 880, .height = 560});
  CHECK_FALSE(config.window->hasBorders);
  CHECK_FALSE(config.updates.has_value());
  CHECK(pointScaleFactor({.width = 880, .height = 560}) == 1);
  setDesignScreen(kDesignScreenSize);
}

TEST_CASE_FIXTURE(SetupArguments, "InstallerRun leaves an app alone that is not started to install, or draws no installer") {
  auto config = configWithInstaller();
  auto plain = configWithInstaller();
  plain.installer.reset();

  CHECK(InstallerRun::start(config, std::span(all).first(1)) == nullptr);
  CHECK(InstallerRun::start(config, std::span(all).first(2)) == nullptr);
  CHECK(InstallerRun::start(plain, all) == nullptr);

  CHECK(config.appKey == "main");
  CHECK(plain.appKey == "main");
  CHECK(InstallerRun::current() == nullptr);
}

TEST_CASE("InstallerRun ends with the exit code of the first answer, closed when there was none") {
  InstallerRun closed("/tmp/install.sh");
  InstallerRun openedOnce("/tmp/install.sh");
  InstallerRun opened("/tmp/install.sh", "/tmp/app");

  openedOnce.answer(InstallerAnswer::OpenOnce);
  opened.answer(InstallerAnswer::Open);
  opened.answer(InstallerAnswer::Close);

  CHECK(closed.exitCode() == 3);
  CHECK(openedOnce.exitCode() == 4);
  CHECK(opened.exitCode() == 0);
}

} // namespace rnwebos
