#include "NowPlayingArtwork.h"

#include "../network/FileUri.h"
#include "../network/HttpGet.h"
#include "../views/ImageDecoder.h"

#include "include/core/SkData.h"
#include "include/core/SkStream.h"
#include "include/encode/SkPngEncoder.h"

#include <memory>
#include <stdexcept>

namespace rnwebos {

namespace {

constexpr PixelSize kLargest{.width = 512, .height = 512};

class ArtworkError final : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

ImageDecodeRequest requestOf(const std::string &url, const std::stop_token &stop) {
  ImageDecodeRequest request{.fit = ImageFit::Contain, .box = kLargest};
  if (auto path = pathOfFileUri(url)) {
    request.path = std::move(*path);
  } else {
    request.bytes = std::make_shared<const std::string>(httpGet(url, stop));
  }
  return request;
}

} // namespace

void fetchArtwork(const std::string &url, const std::filesystem::path &file, const std::stop_token &stop) {
  const auto picture = decodeImageNow(requestOf(url, stop));
  if (picture.image == nullptr) throw ArtworkError(picture.error);
  SkFILEWStream written(file.string().c_str());
  const auto png = SkPngEncoder::Encode(nullptr, picture.image.get(), {});
  if (png == nullptr || !written.write(png->data(), png->size())) throw ArtworkError("cannot write " + file.string());
}

} // namespace rnwebos
