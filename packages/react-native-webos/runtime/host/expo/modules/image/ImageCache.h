#pragma once

#include <optional>
#include <string>

namespace rnwebos::expo {

/// An image file ready to decode, with expo-image's `cacheType`:
/// `none` when it was just downloaded, `disk` when it came from the cache.
struct ImageFile {
  std::string path;
  std::string cacheType;
};

/// The image at `uri` when it is here already: a file URI's own path, or the
/// cached download keyed by `cacheKey` (the URI when empty).
std::optional<ImageFile> imageOnDisk(const std::string &uri, const std::string &cacheKey);

/// The same, downloading the image when it is not here. Blocks; throws
/// std::runtime_error when the image cannot be had.
ImageFile imageFileFor(const std::string &uri, const std::string &cacheKey);

/// The cached file for `cacheKey`, if there is one.
std::optional<std::string> cachedImagePath(const std::string &cacheKey);

/// Deletes every cached download; returns whether there was a cache to delete.
bool clearImageDiskCache();

} // namespace rnwebos::expo
