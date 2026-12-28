#include "Screenshot.h"

#include "Log.h"

#include <simulator_screen.h>

#include <Ecore_Evas.h>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

namespace rntizen::simulator {

namespace {

// Evas picks the format by the name's end. The size matters little, the wait does.
constexpr const char *kUnfinished = ".part.png";
constexpr const char *kFast = "compress=1";

bool writePng(std::vector<std::uint32_t> &pixels, SimulatorSize size, const std::string &path) {
  const std::unique_ptr<Ecore_Evas, decltype(&ecore_evas_free)> canvas(ecore_evas_buffer_new(1, 1), ecore_evas_free);
  auto *image = evas_object_image_add(ecore_evas_get(canvas.get()));
  evas_object_image_size_set(image, size.width, size.height);
  evas_object_image_alpha_set(image, EINA_FALSE);
  evas_object_image_data_set(image, pixels.data());
  return evas_object_image_save(image, path.c_str(), nullptr, kFast) == EINA_TRUE;
}

} // namespace

void saveScreenshot(const std::filesystem::path &path) {
  const auto size = simulatorScreenSize();
  std::vector<std::uint32_t> pixels(static_cast<std::size_t>(size.width) * static_cast<std::size_t>(size.height));
  simulatorScreenDraw(pixels.data(), size.width);
  auto unfinished = path;
  unfinished += kUnfinished;
  std::error_code failed;
  if (writePng(pixels, size, unfinished.string())) std::filesystem::rename(unfinished, path, failed);
  if (failed || !std::filesystem::exists(path)) logWarning("Cannot write the screenshot " + path.string());
}

} // namespace rntizen::simulator
