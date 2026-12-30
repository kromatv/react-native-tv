#pragma once

#include <exception>
#include <memory>
#include <string>
#include <string_view>

namespace rnwebos {

enum class LogLevel { Debug, Info, Warning, Error };

/// Somewhere log lines go besides the process's standard error, which nobody
/// reads on a TV.
class LogSink {
 public:
  virtual ~LogSink() = default;
  virtual void write(LogLevel level, std::string_view message) = 0;
};

/// Logs to standard error and to the installed sink, if any.
/// Safe from any thread.
void log(LogLevel level, std::string_view message);

/// Leaves the query out of every address logged from now on: it may hold a key to a server, and a
/// computer keeps its logs in a file that people send when they ask for help.
void hideQueriesInLogs();

/// `message` with the query of each address in it replaced by an ellipsis.
std::string withoutQueries(std::string_view message);

/// Logs `error` as an exception that reached `boundary`, such as "the main
/// loop", where nothing above catches it.
void logUncaughtException(std::string_view boundary, const std::exception &error) noexcept;

/// Logs an exception of a type not derived from std::exception that reached `boundary`.
void logUncaughtException(std::string_view boundary) noexcept;

/// Replaces the extra sink; `nullptr` removes it.
void setLogSink(std::shared_ptr<LogSink> sink);

std::string_view logLevelName(LogLevel level);

} // namespace rnwebos
