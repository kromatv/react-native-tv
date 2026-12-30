#include "AppInstallerModule.h"

#include "../modules/TurboModuleTest.test.h"
#include "../platform/MainLoop.h"
#include "InstallerRun.h"

#include <doctest/doctest.h>

#include <unistd.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <thread>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;

struct Installer {
  Installer() = default;
  ~Installer() {
    fs::remove(script);
  }
  Installer(const Installer &) = delete;
  Installer &operator=(const Installer &) = delete;

  /// What `install()` answers once a script that ends with `body` ran.
  std::string installWith(const std::string &body) {
    std::ofstream(script) << "#!/bin/sh\n" << body << "\n";
    fs::permissions(script, fs::perms::owner_all);
    const auto promise = testing::call(*runtime, module, "install");
    const auto giveUp = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (invoker->run(*runtime) == 0 && std::chrono::steady_clock::now() < giveUp) {
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return testing::settled(*runtime, promise);
  }

  /// The exit code of the program once its window answered `answer`.
  int endWith(const char *answer) {
    const InstallerRun run(script);
    testing::call(*runtime, module, "finish", facebook::jsi::String::createFromUtf8(*runtime, answer));
    MainLoop::get().run();
    return run.exitCode();
  }

  const fs::path script{fs::temp_directory_path() / ("rn-webos-installer-" + std::to_string(getpid()) + ".sh")};
  const std::unique_ptr<facebook::jsi::Runtime> runtime{testing::makeRuntime()};
  const std::shared_ptr<testing::QueuedInvoker> invoker{std::make_shared<testing::QueuedInvoker>()};
  AppInstallerModule module{invoker, ModuleContext{}};
};

} // namespace

TEST_CASE_FIXTURE(Installer, "AppInstaller says whether the program runs as the installer of its app") {
  const auto isInstaller = [this] {
    return testing::call(*runtime, module, "getConstants").asObject(*runtime).getProperty(*runtime, "isInstaller").getBool();
  };

  CHECK_FALSE(isInstaller());
  const InstallerRun run(script);
  CHECK(isInstaller());
}

TEST_CASE_FIXTURE(Installer, "AppInstaller names how the installation went") {
  const InstallerRun run(script);

  CHECK(installWith("exit 0") == R"(resolved: "installed")");
  CHECK(installWith("exit 10") == R"(resolved: "addedToSteam")");
  CHECK(installWith("exit 11") == R"(resolved: "missingInSteam")");
  CHECK(installWith("exit 1") == R"(resolved: "failed")");
}

TEST_CASE_FIXTURE(Installer, "AppInstaller installs nothing in an app that is not its installer") {
  CHECK(installWith("exit 0") == R"(resolved: "failed")");
}

TEST_CASE_FIXTURE(Installer, "AppInstaller closes the window with its owner's answer") {
  CHECK(endWith("open") == 0);
  CHECK(endWith("close") == 3);
  CHECK(endWith("openOnce") == 4);
}

} // namespace rnwebos
