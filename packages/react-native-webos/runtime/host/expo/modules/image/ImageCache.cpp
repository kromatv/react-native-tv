#include "ImageCache.h"

#include "../../AppDirectories.h"
#include "../../FileIo.h"

#include "network/Digest.h"
#include "views/ImageFetcher.h"

#include <filesystem>
#include <format>
#include <future>
#include <memory>
#include <stdexcept>
#include <string_view>

namespace rnwebos::expo {

namespace {

namespace fs = std::filesystem;

class ImageSourceError : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

bool isRemote(std::string_view uri) {
  const auto end = uri.find("://");
  if (end == std::string_view::npos) return false;
  const auto scheme = uri.substr(0, end);
  return scheme == "http" || scheme == "https";
}

fs::path cacheDirectory() {
  return fs::path(appDirectories().cache) / "ExpoImage";
}

fs::path cachePath(const std::string &cacheKey) {
  return cacheDirectory() / md5Hex(cacheKey);
}

std::string download(const std::string &uri) {
  const auto answered = std::make_shared<std::promise<ImageAnswer>>();
  auto pending = answered->get_future();
  facebook::react::ImageSource source;
  source.uri = uri;
  downloadImage(source, [answered](ImageAnswer answer) { answered->set_value(std::move(answer)); });
  auto answer = pending.get();
  if (!answer.error.empty()) throw ImageSourceError(std::format("Cannot load {}: {}", uri, answer.error));
  return std::move(answer.body);
}

} // namespace

std::optional<ImageFile> imageOnDisk(const std::string &uri, const std::string &cacheKey) {
  std::error_code error;
  if (auto local = localPathOf(uri)) {
    if (!fs::is_regular_file(*local, error)) return std::nullopt;
    return ImageFile{.path = *local, .cacheType = "disk"};
  }
  auto cached = cachedImagePath(cacheKey.empty() ? uri : cacheKey);
  if (!cached) return std::nullopt;
  return ImageFile{.path = std::move(*cached), .cacheType = "disk"};
}

ImageFile imageFileFor(const std::string &uri, const std::string &cacheKey) {
  if (auto here = imageOnDisk(uri, cacheKey)) return *here;
  if (localPathOf(uri)) throw ImageSourceError(std::format("No image file at {}", uri));
  if (!isRemote(uri)) throw ImageSourceError(std::format("Unsupported image source {}", uri));
  const auto path = cachePath(cacheKey.empty() ? uri : cacheKey);
  std::error_code error;
  fs::create_directories(cacheDirectory(), error);
  writeFileAtomically(path, download(uri));
  return {.path = path.generic_string(), .cacheType = "none"};
}

std::optional<std::string> cachedImagePath(const std::string &cacheKey) {
  const auto path = cachePath(cacheKey);
  std::error_code error;
  if (!fs::is_regular_file(path, error) || fs::file_size(path, error) == 0) return std::nullopt;
  return path.generic_string();
}

bool clearImageDiskCache() {
  std::error_code error;
  return fs::remove_all(cacheDirectory(), error) > 0;
}

} // namespace rnwebos::expo
