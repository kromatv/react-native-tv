#include "ProgramPlaces.h"

#include <windows.h>

#include <knownfolders.h>
#include <shlobj.h>

#include <array>
#include <system_error>

namespace rnwebos {

namespace fs = std::filesystem;

fs::path executableDirectory() {
  std::array<wchar_t, 4096> path{};
  const auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
  std::error_code error;
  if (length == 0 || length == path.size()) return fs::current_path(error);
  return fs::path(path.data()).parent_path();
}

fs::path userDataDirectory() {
  wchar_t *path = nullptr;
  const bool found = SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_DEFAULT, nullptr, &path));
  auto directory = found ? fs::path(path) : fs::path();
  CoTaskMemFree(path);
  return directory;
}

} // namespace rnwebos
