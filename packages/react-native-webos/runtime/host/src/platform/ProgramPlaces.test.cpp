#include "ProgramPlaces.h"

#include <doctest/doctest.h>

#include <cstdlib>
#include <optional>
#include <string>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;

/// The variables a user's data directory comes from, given back as they were.
struct UserEnvironment {
  UserEnvironment() : home(valueOf("HOME")), data(valueOf("XDG_DATA_HOME")) {
    unsetenv("XDG_DATA_HOME");
  }
  ~UserEnvironment() {
    giveBack("HOME", home);
    giveBack("XDG_DATA_HOME", data);
  }
  UserEnvironment(const UserEnvironment &) = delete;
  UserEnvironment &operator=(const UserEnvironment &) = delete;

  static std::optional<std::string> valueOf(const char *name) {
    const char *value = std::getenv(name);
    return value != nullptr ? std::optional<std::string>(value) : std::nullopt;
  }

  static void giveBack(const char *name, const std::optional<std::string> &value) {
    if (value) {
      setenv(name, value->c_str(), 1);
    } else {
      unsetenv(name);
    }
  }

  const std::optional<std::string> home;
  const std::optional<std::string> data;
};

} // namespace

TEST_CASE("executableDirectory is the folder of the program that runs") {
  CHECK(fs::exists(executableDirectory()));
  CHECK(executableDirectory().is_absolute());
}

TEST_CASE_FIXTURE(UserEnvironment, "userDataDirectory is the user's own, or none without a home") {
  setenv("HOME", "/home/someone", 1);
#if defined(__APPLE__)
  CHECK(userDataDirectory() == "/home/someone/Library/Application Support");
#else
  CHECK(userDataDirectory() == "/home/someone/.local/share");
  setenv("XDG_DATA_HOME", "/data", 1);
  CHECK(userDataDirectory() == "/data");
  setenv("XDG_DATA_HOME", "relative", 1);
  CHECK(userDataDirectory() == "/home/someone/.local/share");
#endif

  unsetenv("HOME");
  CHECK(userDataDirectory().empty());
}

} // namespace rnwebos
