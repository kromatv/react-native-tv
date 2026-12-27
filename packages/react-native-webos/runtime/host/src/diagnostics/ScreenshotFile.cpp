#include "ScreenshotFile.h"

#include "../logging/Log.h"
#include "../threading/ThreadName.h"

#include "include/core/SkPixmap.h"
#include "include/core/SkStream.h"
#include "include/encode/SkPngEncoder.h"

#include <cstdio>
#include <thread>
#include <utility>

namespace rnwebos {

namespace {

constexpr int kFastCompression = 1;

bool encode(const ScreenCapture &capture, const std::string &path) {
  const auto format =
      SkImageInfo::Make(capture.width, capture.height, kBGRA_8888_SkColorType, kOpaque_SkAlphaType);
  const SkPixmap pixels(format, capture.pixels.data(), static_cast<std::size_t>(capture.stride));
  SkPngEncoder::Options options;
  options.fZLibLevel = kFastCompression;
  options.fFilterFlags = SkPngEncoder::FilterFlag::kSub;
  SkFILEWStream file(path.c_str());
  return file.isValid() && SkPngEncoder::Encode(&file, pixels, options);
}

void write(const ScreenCapture &capture, const std::string &path) {
  const auto partial = path + ".part";
  if (encode(capture, partial) && std::rename(partial.c_str(), path.c_str()) == 0) return;
  std::remove(partial.c_str());
  log(LogLevel::Warning, "Cannot write the screenshot " + path);
}

} // namespace

void saveScreenshot(ScreenCapture capture, std::string path) {
  static std::jthread writer;
  writer = std::jthread([capture = std::move(capture), path = std::move(path)] {
    nameThisThread("screenshot");
    write(capture, path);
  });
}

} // namespace rnwebos
