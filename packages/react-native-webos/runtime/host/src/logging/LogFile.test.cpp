#include "LogFile.h"

#include <doctest/doctest.h>

#include <fcntl.h>
#include <unistd.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;

/// This program's output sent where a program started from a desktop has it: nowhere.
struct DesktopStart {
  DesktopStart() {
    fs::remove_all(directory);
    std::fflush(stderr);
    const int nowhere = open("/dev/null", O_WRONLY);
    dup2(nowhere, STDERR_FILENO);
    close(nowhere);
  }
  ~DesktopStart() {
    std::fflush(stdout);
    dup2(output, STDOUT_FILENO);
    dup2(errors, STDERR_FILENO);
    close(output);
    close(errors);
    fs::remove_all(directory);
  }
  DesktopStart(const DesktopStart &) = delete;
  DesktopStart &operator=(const DesktopStart &) = delete;

  std::string read(const char *name) const {
    std::ifstream file(directory / name);
    return {std::istreambuf_iterator<char>(file), {}};
  }

  const int output{dup(STDOUT_FILENO)};
  const int errors{dup(STDERR_FILENO)};
  const fs::path directory{fs::temp_directory_path() / ("rn-webos-log-file-test-" + std::to_string(getpid()))};
};

} // namespace

TEST_CASE_FIXTURE(DesktopStart, "keepLogsIn keeps this start's logs, and the last one's beside them") {
  fs::create_directories(directory);
  std::ofstream(directory / "log.txt") << "the start before\n";

  keepLogsIn(directory);
  std::fputs("this start\n", stderr);

  CHECK(read("log.txt") == "this start\n");
  CHECK(read("log.previous.txt") == "the start before\n");
}

TEST_CASE_FIXTURE(DesktopStart, "keepLogsIn leaves the logs to whoever started the app and reads them") {
  keepLogsIn(directory);
  fs::remove_all(directory);

  keepLogsIn(directory);

  CHECK_FALSE(fs::exists(directory));
}

} // namespace rnwebos
