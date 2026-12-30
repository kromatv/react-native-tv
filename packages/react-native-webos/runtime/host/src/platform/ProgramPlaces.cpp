#include "ProgramPlaces.h"

#include <cstdlib>
#include <system_error>

#if defined(__APPLE__)
#include <mach-o/dyld.h>

#include <array>
#include <cstdint>
#endif

namespace rnwebos {

namespace fs = std::filesystem;

namespace {

fs::path inHome(const char *directory) {
  const char *home = std::getenv("HOME");
  return home != nullptr && *home != '\0' ? fs::path(home) / directory : fs::path();
}

} // namespace

#if defined(__APPLE__)
fs::path executableDirectory() {
  std::error_code error;
  std::array<char, 4096> path{};
  auto size = static_cast<std::uint32_t>(path.size());
  if (_NSGetExecutablePath(path.data(), &size) != 0) return fs::current_path(error);
  const auto executable = fs::canonical(path.data(), error);
  return error ? fs::current_path(error) : executable.parent_path();
}

fs::path userDataDirectory() {
  return inHome("Library/Application Support");
}
#else
fs::path executableDirectory() {
  std::error_code error;
  const auto executable = fs::read_symlink("/proc/self/exe", error);
  return error ? fs::current_path(error) : executable.parent_path();
}

fs::path userDataDirectory() {
  if (const char *data = std::getenv("XDG_DATA_HOME"); data != nullptr && *data == '/') return data;
  return inHome(".local/share");
}
#endif

} // namespace rnwebos
