#include "NowPlayingArtwork.h"

#include "../network/FileUri.h"
#include "../views/ImageDecoder.h"

#include "include/core/SkBitmap.h"
#include "include/core/SkColor.h"
#include "include/core/SkStream.h"
#include "include/encode/SkPngEncoder.h"

#include <doctest/doctest.h>

#include <fstream>
#include <iterator>
#include <stdexcept>

namespace rnwebos {

namespace {

std::filesystem::path poster() {
  const auto file = std::filesystem::temp_directory_path() / "rn-webos-poster.png";
  SkBitmap pixels;
  pixels.allocN32Pixels(1000, 1500, true);
  pixels.eraseColor(SK_ColorRED);
  SkFILEWStream stream(file.string().c_str());
  REQUIRE(SkPngEncoder::Encode(&stream, pixels.pixmap(), {}));
  return file;
}

std::string bytesIn(const std::filesystem::path &file) {
  std::ifstream stream(file, std::ios::binary);
  return {std::istreambuf_iterator(stream), {}};
}

} // namespace

TEST_CASE("a poster becomes a PNG no larger than a panel draws") {
  const auto from = poster();
  const auto file = std::filesystem::temp_directory_path() / "rn-webos-artwork";

  fetchArtwork(fileUri(from.string()), file, {});

  const auto size = encodedImageSize(bytesIn(file));
  CHECK(bytesIn(file).starts_with("\x89PNG"));
  CHECK(size.width < 1000);
  CHECK(size.width >= 341);
  std::filesystem::remove(from);
  std::filesystem::remove(file);
}

TEST_CASE("an address with no picture is an error") {
  CHECK_THROWS_AS(fetchArtwork("file:///nothing/here.jpg", "/tmp/never", {}), std::runtime_error);
}

} // namespace rnwebos
