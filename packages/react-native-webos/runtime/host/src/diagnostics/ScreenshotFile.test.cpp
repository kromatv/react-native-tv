#include "ScreenshotFile.h"

#include "include/codec/SkCodec.h"
#include "include/codec/SkPngDecoder.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkStream.h"

#include <doctest/doctest.h>
#include <unistd.h>

#include <chrono>
#include <filesystem>
#include <thread>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;

bool appears(const fs::path &file) {
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
  while (!fs::exists(file) && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  return fs::exists(file);
}

SkBitmap readPng(const fs::path &file) {
  const auto codec = SkPngDecoder::Decode(SkFILEStream::Make(file.c_str()), nullptr);
  REQUIRE(codec != nullptr);
  SkBitmap bitmap;
  bitmap.allocPixels(codec->getInfo().makeColorType(kRGBA_8888_SkColorType));
  REQUIRE(codec->getPixels(bitmap.pixmap()) == SkCodec::kSuccess);
  return bitmap;
}

} // namespace

TEST_CASE("saveScreenshot writes the picture whole, over black where the scene lets the video plane through") {
  const auto file = fs::temp_directory_path() / ("rn-webos-screenshot-" + std::to_string(getpid()) + ".png");

  saveScreenshot({.width = 2, .height = 1, .stride = 8, .pixels = {10, 20, 30, 255, 0, 0, 0, 0}}, file);
  REQUIRE(appears(file));

  const auto picture = readPng(file);
  CHECK(picture.width() == 2);
  CHECK(picture.height() == 1);
  CHECK(picture.getColor(0, 0) == SkColorSetARGB(255, 30, 20, 10));
  CHECK(picture.getColor(1, 0) == SK_ColorBLACK);
  CHECK_FALSE(fs::exists(file.string() + ".part"));
  fs::remove(file);
}

} // namespace rnwebos
