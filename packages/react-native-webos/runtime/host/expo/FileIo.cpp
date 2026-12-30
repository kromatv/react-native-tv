#include "FileIo.h"

#include "Uuid.h"
#include "network/FileUri.h"

#include <fstream>
#include <iterator>
#include <system_error>

namespace rnwebos::expo {

std::optional<std::string> readFile(const std::filesystem::path &path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) return std::nullopt;
  std::string data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  if (file.bad()) return std::nullopt;
  return data;
}

void writeFileAtomically(const std::filesystem::path &path, std::string_view data) {
  const auto temporary = path.parent_path() / ("." + path.filename().string() + "." + uuidV4() + ".tmp");
  {
    std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
    file.write(data.data(), static_cast<std::streamsize>(data.size()));
    file.close();
    if (!file) {
      std::error_code ignored;
      std::filesystem::remove(temporary, ignored);
      throw FileWriteError("Cannot write " + path.string());
    }
  }
  std::error_code error;
  std::filesystem::rename(temporary, path, error);
  if (error) {
    std::filesystem::remove(temporary, error);
    throw FileWriteError("Cannot write " + path.string());
  }
}

std::optional<std::string> localPathOf(const std::string &uri) {
  if (std::filesystem::path(uri).is_absolute()) return uri;
  return pathOfFileUri(uri);
}

} // namespace rnwebos::expo
