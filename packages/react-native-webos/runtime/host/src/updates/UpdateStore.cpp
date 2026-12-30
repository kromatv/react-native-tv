#include "UpdateStore.h"

#include <fstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace rnwebos {

namespace fs = std::filesystem;

namespace {

#if defined(__APPLE__)
constexpr std::string_view kInstaller = ".tgz";
#else
constexpr std::string_view kInstaller = ".exe";
#endif
constexpr std::string_view kDownload = ".part";
constexpr std::string_view kTried = ".tried";

std::vector<fs::path> filesIn(const fs::path &directory) {
  std::vector<fs::path> files;
  std::error_code error;
  for (fs::directory_iterator entry(directory, error); !error && entry != fs::directory_iterator(); entry.increment(error)) {
    files.push_back(entry->path());
  }
  return files;
}

void removeFile(const fs::path &file) {
  std::error_code error;
  fs::remove(file, error);
}

} // namespace

UpdateStore::UpdateStore(fs::path directory) : directory_(std::move(directory)) {}

fs::path UpdateStore::fileOf(const SemanticVersion &version, std::string_view extension) const {
  return directory_ / (version.text() + std::string(extension));
}

std::optional<SemanticVersion> UpdateStore::waiting() const {
  std::optional<SemanticVersion> newest;
  for (const auto &file : filesIn(directory_)) {
    if (file.extension() != kInstaller) continue;
    auto version = SemanticVersion::parse(file.stem().string());
    if (version && (!newest || *version > *newest)) newest = std::move(version);
  }
  return newest;
}

fs::path UpdateStore::installerOf(const SemanticVersion &version) const {
  return fileOf(version, kInstaller);
}

fs::path UpdateStore::beginDownload(const SemanticVersion &version) const {
  fs::create_directories(directory_);
  return fileOf(version, kDownload);
}

void UpdateStore::keep(const SemanticVersion &version) const {
  fs::rename(fileOf(version, kDownload), installerOf(version));
  for (const auto &file : filesIn(directory_)) {
    if (file != installerOf(version)) removeFile(file);
  }
}

void UpdateStore::forgetUpTo(const SemanticVersion &installed) const {
  for (const auto &file : filesIn(directory_)) {
    const auto version = SemanticVersion::parse(file.stem().string());
    if (!version || *version <= installed || file.extension() == kDownload) removeFile(file);
  }
}

bool UpdateStore::isFirstTry(const SemanticVersion &version) const {
  const auto mark = fileOf(version, kTried);
  if (std::error_code error; fs::exists(mark, error)) return false;
  // A directory that holds no mark would have the app try for ever.
  return static_cast<bool>(std::ofstream(mark));
}

} // namespace rnwebos
