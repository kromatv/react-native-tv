#include "Log.h"

#include <doctest/doctest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace rnwebos {

namespace {

class RecordingSink final : public LogSink {
 public:
  void write(LogLevel level, std::string_view message) override { lines.emplace_back(level, std::string(message)); }

  std::vector<std::pair<LogLevel, std::string>> lines;
};

std::shared_ptr<RecordingSink> installRecordingSink() {
  auto sink = std::make_shared<RecordingSink>();
  setLogSink(sink);
  return sink;
}

} // namespace

TEST_CASE("log writes to the installed sink until it is removed") {
  auto sink = installRecordingSink();

  log(LogLevel::Warning, "first");
  setLogSink(nullptr);
  log(LogLevel::Warning, "second");

  REQUIRE(sink->lines.size() == 1);
  CHECK(sink->lines[0].first == LogLevel::Warning);
  CHECK(sink->lines[0].second == "first");
}

TEST_CASE("logUncaughtException names the boundary and what the exception says") {
  auto sink = installRecordingSink();

  try {
    throw std::runtime_error("boom");
  } catch (const std::exception &error) {
    logUncaughtException("the main loop", error);
  }
  try {
    throw 42;
  } catch (...) {
    logUncaughtException("rn-js");
  }
  setLogSink(nullptr);

  REQUIRE(sink->lines.size() == 2);
  CHECK(sink->lines[0].first == LogLevel::Error);
  CHECK(sink->lines[0].second == "Uncaught exception on the main loop: boom");
  CHECK(sink->lines[1].second == "Uncaught exception on rn-js, not a std::exception");
}

TEST_CASE("log hands every level to the sink as it was given") {
  auto sink = installRecordingSink();

  log(LogLevel::Debug, "d");
  log(LogLevel::Info, "i");
  log(LogLevel::Warning, "w");
  log(LogLevel::Error, "e");
  setLogSink(nullptr);

  REQUIRE(sink->lines.size() == 4);
  CHECK(sink->lines[0].first == LogLevel::Debug);
  CHECK(sink->lines[1].first == LogLevel::Info);
  CHECK(sink->lines[2].first == LogLevel::Warning);
  CHECK(sink->lines[3].first == LogLevel::Error);
}

TEST_CASE("an address loses its query, and what is around it stays") {
  CHECK(withoutQueries("loading https://a.tv/clip.mp4?ticket=s3cret, then (http://b.tv/x?k=1)") ==
        "loading https://a.tv/clip.mp4?... then (http://b.tv/x?...)");
  CHECK(withoutQueries("https://a.tv/clip.mp4") == "https://a.tv/clip.mp4");
  CHECK(withoutQueries("Is https://a.tv there?") == "Is https://a.tv there?");
  CHECK(withoutQueries("no address? none") == "no address? none");
}

TEST_CASE("queries are left out of the log from when the host asks for it") {
  auto sink = installRecordingSink();

  log(LogLevel::Info, "https://a.tv/?k=1");
  hideQueriesInLogs();
  log(LogLevel::Info, "https://a.tv/?k=1");
  setLogSink(nullptr);

  REQUIRE(sink->lines.size() == 2);
  CHECK(sink->lines[0].second == "https://a.tv/?k=1");
  CHECK(sink->lines[1].second == "https://a.tv/?...");
}

TEST_CASE("logLevelName names every level") {
  CHECK(logLevelName(LogLevel::Debug) == "debug");
  CHECK(logLevelName(LogLevel::Info) == "info");
  CHECK(logLevelName(LogLevel::Warning) == "warn");
  CHECK(logLevelName(LogLevel::Error) == "error");
}

} // namespace rnwebos
