#pragma once

#include <string>

namespace rntizen {

/// What the TV says about itself, read once from Tizen's system info.
struct DeviceProfile {
  std::string modelName;
  std::string platformVersion;
  std::string buildString;
  /// The language of the TV's menus, as a BCP 47 tag.
  std::string locale;
  int screenWidth;
  int screenHeight;
};

DeviceProfile readDeviceProfile();

} // namespace rntizen
