#include "Log.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <exception>
#include <format>
#include <mutex>
#include <string>

namespace rnwebos {

namespace {

constexpr std::string_view kEndsAddress = " \t\r\n\"'<>()";

std::atomic<bool> hidesQueries{false};

struct InstalledSink {
  std::mutex mutex;
  std::shared_ptr<LogSink> sink;
};

InstalledSink &installedSink() {
  static InstalledSink installed;
  return installed;
}

std::shared_ptr<LogSink> currentSink() {
  auto &installed = installedSink();
  std::lock_guard lock(installed.mutex);
  return installed.sink;
}

} // namespace

std::string_view logLevelName(LogLevel level) {
  using enum LogLevel;
  switch (level) {
    case Debug:
      return "debug";
    case Info:
      return "info";
    case Warning:
      return "warn";
    case Error:
      return "error";
  }
  return "info";
}

void hideQueriesInLogs() {
  hidesQueries = true;
}

std::string withoutQueries(std::string_view message) {
  std::string kept;
  while (true) {
    const auto address = message.find("://");
    if (address == std::string_view::npos) return kept.append(message);
    const auto end = std::min(message.find_first_of(kEndsAddress, address), message.size());
    const auto query = message.find('?', address);
    kept.append(message.substr(0, std::min(query, end)));
    if (query < end) kept.append("?...");
    message.remove_prefix(end);
  }
}

void log(LogLevel level, std::string_view logged) {
  const std::string message = hidesQueries ? withoutQueries(logged) : std::string(logged);
  const auto line = std::format("[{}] {}\n", logLevelName(level), message);
  std::fwrite(line.data(), 1, line.size(), stderr);
  if (auto sink = currentSink()) {
    sink->write(level, message);
  }
}

void logUncaughtException(std::string_view boundary, const std::exception &error) noexcept {
  log(LogLevel::Error, std::format("Uncaught exception on {}: {}", boundary, error.what()));
}

void logUncaughtException(std::string_view boundary) noexcept {
  log(LogLevel::Error, std::format("Uncaught exception on {}, not a std::exception", boundary));
}

void setLogSink(std::shared_ptr<LogSink> sink) {
  auto &installed = installedSink();
  std::lock_guard lock(installed.mutex);
  installed.sink = std::move(sink);
}

} // namespace rnwebos
