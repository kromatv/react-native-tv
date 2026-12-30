#include "LogFile.h"

#include "Log.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <string>
#include <system_error>

namespace rnwebos {

namespace fs = std::filesystem;

namespace {

constexpr int kPrivate = 0600;

/// A program started from a desktop writes nowhere: to no handle on Windows, to `/dev/null` elsewhere.
bool isWrittenSomewhere() {
#if defined(_WIN32)
  return _get_osfhandle(STDERR_FILENO) >= 0;
#else
  struct stat output{};
  struct stat nowhere{};
  if (fstat(STDERR_FILENO, &output) != 0) return false;
  return stat("/dev/null", &nowhere) != 0 || output.st_rdev != nowhere.st_rdev || !S_ISCHR(output.st_mode);
#endif
}

} // namespace

void keepLogsIn(const fs::path &directory) {
  if (isWrittenSomewhere()) return;
  std::error_code error;
  fs::create_directories(directory, error);
  const auto current = directory / "log.txt";
  fs::rename(current, directory / "log.previous.txt", error);
  const int file = open(current.string().c_str(), O_WRONLY | O_CREAT | O_TRUNC, kPrivate);
  if (file < 0) return;
#if defined(_WIN32)
  // A windowed program's stderr is bound to nothing until it is opened again.
  if (std::freopen("NUL", "w", stderr) == nullptr) return;
#endif
  dup2(file, fileno(stderr));
  if (fileno(stderr) != STDERR_FILENO) dup2(file, STDERR_FILENO);
  dup2(file, STDOUT_FILENO);
  close(file);
  std::setvbuf(stderr, nullptr, _IONBF, 0);
}

} // namespace rnwebos
