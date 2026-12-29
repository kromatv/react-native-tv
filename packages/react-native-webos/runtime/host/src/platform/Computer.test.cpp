#include "Computer.h"

#include <doctest/doctest.h>

#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;

struct FakeRoot {
  FakeRoot() {
    fs::remove_all(path);
    fs::create_directories(path);
  }
  ~FakeRoot() {
    fs::remove_all(path);
  }
  FakeRoot(const FakeRoot &) = delete;
  FakeRoot &operator=(const FakeRoot &) = delete;

  void write(const fs::path &file, const std::string &text) const {
    fs::create_directories((path / file).parent_path());
    std::ofstream(path / file) << text;
  }

  const fs::path path{fs::temp_directory_path() / ("rn-webos-computer-test-" + std::to_string(getpid()))};
};

} // namespace

TEST_CASE_FIXTURE(FakeRoot, "readComputer calls Valve's machines by the names they are sold under") {
  write("sys/class/dmi/id/sys_vendor", "Valve\n");
  write("sys/class/dmi/id/product_name", "Galileo\n");
  write("etc/os-release", "NAME=\"SteamOS\"\nID=steamos\nVERSION_ID=3.8.28\n");

  const auto computer = readComputer(path);

  CHECK(computer.maker == "Valve");
  CHECK(computer.model == "Steam Deck OLED");
  CHECK(computer.system == "SteamOS");
  CHECK(computer.systemVersion == "3.8.28");
}

TEST_CASE_FIXTURE(FakeRoot, "readComputer says Linux where the firmware and the system say nothing") {
  write("sys/class/dmi/id/product_name", "To Be Filled By O.E.M. \n");

  const auto computer = readComputer(path);

  CHECK(computer.maker == "Linux");
  CHECK(computer.model == "Linux PC");
  CHECK(computer.system == "Linux");
  CHECK(computer.systemVersion.empty());
}

TEST_CASE_FIXTURE(FakeRoot, "readComputer reads the computer's own system from inside a sandbox") {
  write("etc/os-release", "NAME=\"Runtime\"\n");
  write("run/host/os-release", "NAME=\"Bazzite\"\nVERSION_ID=42\n");

  CHECK(readComputer(path).system == "Bazzite");
}

} // namespace rnwebos
