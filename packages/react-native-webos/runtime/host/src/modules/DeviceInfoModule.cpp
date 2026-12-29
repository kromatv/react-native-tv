#include "DeviceInfoModule.h"

#include "../mounting/LogicalScreen.h"
#include "PlatformModuleRegistry.h"

#include <jsi/JSIDynamic.h>

namespace rnwebos {

folly::dynamic dimensionsOf(int width, int height) {
  const facebook::react::Size window{
      .width = static_cast<facebook::react::Float>(width), .height = static_cast<facebook::react::Float>(height)};
  const auto scale = pointScaleFactor(window);
  const auto screen = logicalScreenSize(window);
  folly::dynamic metrics = folly::dynamic::object("width", screen.width)("height", screen.height)("scale", scale)(
      "fontScale", 1)("densityDpi", 160 * scale);
  return folly::dynamic::object("window", metrics)("screen", metrics);
}

DeviceInfoModule::DeviceInfoModule(
    std::shared_ptr<facebook::react::CallInvoker> jsInvoker,
    const ModuleContext &context)
    : NativeDeviceInfoCxxSpec(std::move(jsInvoker)), device_(context.device) {}

facebook::jsi::Object DeviceInfoModule::getConstants(facebook::jsi::Runtime &runtime) {
  folly::dynamic constants =
      folly::dynamic::object("Dimensions", dimensionsOf(device_.screenWidth, device_.screenHeight));
  return facebook::jsi::valueFromDynamic(runtime, constants).asObject(runtime);
}

RN_WEBOS_PLATFORM_MODULE("DeviceInfo", DeviceInfoModule);

} // namespace rnwebos
