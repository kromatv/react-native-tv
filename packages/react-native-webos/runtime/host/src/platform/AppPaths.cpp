#include "AppPaths.h"

#include "ProgramPlaces.h"
#if RN_WEBOS_COMPUTER
#include "../HostConfig.h"
#include "../logging/Log.h"
#endif

#include <unistd.h>

#include <cstdlib>
#include <filesystem>
#include <system_error>

namespace rnwebos {

namespace fs = std::filesystem;

namespace {

std::string withTrailingSlash(std::string path) {
  if (!path.empty() && path.back() != '/') path += '/';
  return path;
}

std::string environment(const char *name) {
  const char *value = std::getenv(name);
  return value != nullptr ? value : "";
}

bool makeWritable(const fs::path &directory) {
  std::error_code error;
  fs::create_directories(directory, error);
  return !error && access(directory.string().c_str(), W_OK | X_OK) == 0;
}

fs::path temporaryRoot() {
  std::error_code error;
  auto pattern = (fs::temp_directory_path(error) / "rn-webos-XXXXXX").generic_string();
  if (error || mkdtemp(pattern.data()) == nullptr) return {};
  return pattern;
}

#if defined(__APPLE__) && RN_WEBOS_COMPUTER
// A signature covers everything beside the executable of a bundle as code.
constexpr const char *kResources = "../Resources/res";
#else
constexpr const char *kResources = "res";
#endif

fs::path resourceDirectory(const AppPathSources &sources) {
  return sources.resourceOverride.empty() ? fs::path(sources.executableDirectory) / kResources : fs::path(sources.resourceOverride);
}

#if RN_WEBOS_COMPUTER
/// The app's own directory among this user's, since a program does not write where it is installed.
std::string dataDirectoryOfUser(const AppPathSources &sources) {
  const auto directory = userDataDirectory();
  if (directory.empty()) return {};
  try {
    const auto id = loadHostConfig(resourceDirectory(sources).string()).packageId;
    return id.empty() ? std::string() : (directory / id).string();
  } catch (const HostConfigError &error) {
    log(LogLevel::Error, error.what());
    return {};
  }
}
#endif

} // namespace

AppPaths resolveAppPaths(const AppPathSources &sources) {
  const fs::path app(sources.executableDirectory);
  auto root = sources.dataOverride.empty() ? app / "appdata" : fs::path(sources.dataOverride);
  if (!makeWritable(root / "data") || !makeWritable(root / "cache")) {
    root = temporaryRoot();
    makeWritable(root / "data");
    makeWritable(root / "cache");
  }
  return {
      .resource = withTrailingSlash(resourceDirectory(sources).generic_string()),
      .data = withTrailingSlash((root / "data").generic_string()),
      .cache = withTrailingSlash((root / "cache").generic_string()),
  };
}

namespace {

AppPathSources sourcesOfProgram() {
  AppPathSources sources{
      .executableDirectory = executableDirectory().string(),
      .resourceOverride = environment("RN_WEBOS_RESOURCE_DIR"),
      .dataOverride = environment("RN_WEBOS_APP_DATA_DIR"),
  };
#if RN_WEBOS_COMPUTER
  if (sources.dataOverride.empty()) sources.dataOverride = dataDirectoryOfUser(sources);
#endif
  return sources;
}

} // namespace

const AppPaths &appPaths() {
  static const AppPaths paths = resolveAppPaths(sourcesOfProgram());
  return paths;
}

fs::path directoryOfUser() {
  return fs::path(appPaths().data).parent_path().parent_path();
}

} // namespace rnwebos
