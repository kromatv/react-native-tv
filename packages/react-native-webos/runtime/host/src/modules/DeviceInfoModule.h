#pragma once

#include "ModuleContext.h"

#include <FBReactNativeSpec/FBReactNativeSpecJSI.h>

namespace rnwebos {

/// What `Dimensions` says of a window of `width` by `height` pixels: its
/// logical screen, at the scale that fits the design's.
folly::dynamic dimensionsOf(int width, int height);

/// `DeviceInfo`: what `Dimensions` and `useWindowDimensions` report. A TV's
/// window is the logical 1920x1080 screen, at the scale that fits it.
class DeviceInfoModule final : public facebook::react::NativeDeviceInfoCxxSpec<DeviceInfoModule> {
 public:
  DeviceInfoModule(std::shared_ptr<facebook::react::CallInvoker> jsInvoker, const ModuleContext &context);

  facebook::jsi::Object getConstants(facebook::jsi::Runtime &runtime);

 private:
  DeviceProfile device_;
};

} // namespace rnwebos
