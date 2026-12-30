#include "HostConfig.h"

#include <folly/json.h>

#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace rnwebos {

namespace {

constexpr const char *kConfigFile = "react-native-webos.json";
constexpr std::size_t kMaxConfigBytes = 64 * 1024;

std::string readConfigText(const std::string &path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) throw HostConfigError("cannot open " + path);
  std::ostringstream contents;
  contents << file.rdbuf();
  auto text = contents.str();
  if (text.size() > kMaxConfigBytes) throw HostConfigError(path + " is larger than 64 KiB");
  return text;
}

std::string requireString(const folly::dynamic &config, const char *field) {
  auto value = config.get_ptr(field);
  if (value == nullptr || !value->isString() || value->getString().empty()) {
    throw HostConfigError(std::string(kConfigFile) + ": `" + field + "` must be a non-empty string");
  }
  return value->getString();
}

std::optional<std::string> optionalString(const folly::dynamic &config, const char *field) {
  auto value = config.get_ptr(field);
  if (value == nullptr || value->isNull()) return std::nullopt;
  if (!value->isString()) throw HostConfigError(std::string(kConfigFile) + ": `" + field + "` must be a string");
  return value->getString();
}

bool optionalBool(const folly::dynamic &config, const char *field) {
  auto value = config.get_ptr(field);
  if (value == nullptr || value->isNull()) return false;
  if (!value->isBool()) throw HostConfigError(std::string(kConfigFile) + ": `" + field + "` must be a boolean");
  return value->getBool();
}

std::optional<LogEndpoint> optionalLogEndpoint(const folly::dynamic &config) {
  auto value = config.get_ptr("log");
  if (value == nullptr || value->isNull()) return std::nullopt;
  auto port = value->isObject() ? value->get_ptr("port") : nullptr;
  if (port == nullptr || !port->isInt() || port->getInt() <= 0 ||
      port->getInt() > std::numeric_limits<std::uint16_t>::max()) {
    throw HostConfigError(std::string(kConfigFile) + ": `log.port` must be a TCP port");
  }
  return LogEndpoint{.host = requireString(*value, "host"), .port = static_cast<std::uint16_t>(port->getInt())};
}

int requireLength(const folly::dynamic &window, const char *owner, const char *field) {
  constexpr int kLongest = 16'384;
  const auto *value = window.get_ptr(field);
  if (value == nullptr || !value->isInt() || value->getInt() <= 0 || value->getInt() > kLongest) {
    throw HostConfigError(std::string(kConfigFile) + ": `" + owner + "." + field + "` must be a number of points");
  }
  return static_cast<int>(value->getInt());
}

std::optional<WindowConfig> optionalWindow(const folly::dynamic &config) {
  const auto *window = config.get_ptr("window");
  if (window == nullptr || window->isNull()) return std::nullopt;
  if (!window->isObject()) throw HostConfigError(std::string(kConfigFile) + ": `window` must be an object");
  return WindowConfig{
      .title = requireString(*window, "title"),
      .size = {.width = requireLength(*window, "window", "width"), .height = requireLength(*window, "window", "height")},
      .minimum = {.width = requireLength(*window, "window", "minWidth"), .height = requireLength(*window, "window", "minHeight")},
  };
}

std::optional<InstallerConfig> optionalInstaller(const folly::dynamic &config) {
  const auto *installer = config.get_ptr("installer");
  if (installer == nullptr || installer->isNull()) return std::nullopt;
  if (!installer->isObject()) throw HostConfigError(std::string(kConfigFile) + ": `installer` must be an object");
  return InstallerConfig{
      .appKey = requireString(*installer, "appKey"),
      .size = {
          .width = requireLength(*installer, "installer", "width"),
          .height = requireLength(*installer, "installer", "height")},
  };
}

std::optional<UpdatesConfig> optionalUpdates(const folly::dynamic &config) {
  const auto *updates = config.get_ptr("updates");
  if (updates == nullptr || updates->isNull()) return std::nullopt;
  if (!updates->isObject()) throw HostConfigError(std::string(kConfigFile) + ": `updates` must be an object");
  return UpdatesConfig{
      .feed = requireString(*updates, "feed"),
      .publicKey = requireString(*updates, "publicKey"),
      .version = requireString(*updates, "version"),
  };
}

} // namespace

HostConfig loadHostConfig(const std::string &resourceDir) {
  const auto config = folly::parseJson(readConfigText(resourceDir + "/" + kConfigFile));
  if (!config.isObject()) throw HostConfigError(std::string(kConfigFile) + " must hold a JSON object");
  return HostConfig{
      .appKey = requireString(config, "appKey"),
      .packageId = optionalString(config, "packageId").value_or(""),
      .bundleFile = requireString(config, "bundleFile"),
      .bundleUrl = optionalString(config, "bundleUrl"),
      .logEndpoint = optionalLogEndpoint(config),
      .window = optionalWindow(config),
      .installer = optionalInstaller(config),
      .updates = optionalUpdates(config),
      .development = optionalBool(config, "development"),
      .resourceDir = resourceDir,
  };
}

} // namespace rnwebos
