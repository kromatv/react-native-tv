#pragma once

#include <react-native-tizen/react-native-tizen.h>

#include <string>

namespace rntizen::simulator {

inline void logInfo(const std::string &message) {
  rn_tizen_log(1, message.c_str());
}

inline void logWarning(const std::string &message) {
  rn_tizen_log(2, message.c_str());
}

} // namespace rntizen::simulator
