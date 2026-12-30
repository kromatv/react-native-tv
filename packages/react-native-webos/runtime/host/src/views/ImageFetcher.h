#pragma once

#include <react/renderer/imagemanager/primitives.h>

#include <functional>
#include <memory>
#include <string>
#include <string_view>

namespace rnwebos {

/// An image's encoded bytes, or why there are none.
struct FetchedImage {
  std::shared_ptr<const std::string> bytes;
  std::string error;
  int status{0};
};

/// A fetch in flight. Dropping it drops the result.
class ImageFetch;

/// Fetches the bytes of an `http`, `https` or `data:` image without blocking
/// the main loop: downloads run on an HttpEngine of their own, and recent
/// downloads are kept in memory so a remounted poster appears at once. `done`
/// runs on the main loop while the returned fetch is alive. Main thread only.
std::shared_ptr<ImageFetch> fetchImage(const facebook::react::ImageSource &source, std::function<void(FetchedImage)> done);

/// What a server answered for an image: its encoded bytes, or an error.
struct ImageAnswer {
  int status{0};
  std::string body;
  std::string error;
};

/// Downloads an `http` or `https` image and calls `done` on the engine's thread,
/// which must not block. The connections are shared and stay open: a server far
/// away is greeted once, and not before each image. Any thread.
void downloadImage(const facebook::react::ImageSource &source, std::function<void(ImageAnswer)> done);

/// Whether `uri` names something `fetchImage` fetches rather than a file.
bool isFetchedUri(std::string_view uri);

} // namespace rnwebos
