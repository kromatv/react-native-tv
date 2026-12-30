#pragma once

#include "views/PixelGeometry.h"

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>

namespace rnwebos {

/// Where log lines are streamed during development.
struct LogEndpoint {
  std::string host;
  std::uint16_t port;
};

/// The window an app opens in on a computer, in the points of its display.
struct WindowConfig {
  std::string title;
  /// What it opens at until its owner changes it.
  PixelSize size;
  PixelSize minimum;
  /// Without them it has no title bar either, and keeps its size.
  bool hasBorders{true};
};

/// The installer an app draws itself, for a program started to install it.
struct InstallerConfig {
  /// What the app registers its component as.
  std::string appKey;
  /// The size of its window, in points.
  PixelSize size;
};

/// Where an app on a computer finds its updates (docs/windows.md, Updates).
struct UpdatesConfig {
  /// The address of the feed.
  std::string feed;
  /// The minisign key its installers are signed with.
  std::string publicKey;
  /// The app's own version.
  std::string version;
};

/// `react-native-webos.json`, written into the package's `res` directory by
/// `rn-webos`. A bundle comes from `bundleUrl` (a dev server) when set, from the
/// packaged `bundleFile` otherwise. See docs/runtime-config.md.
struct HostConfig {
  std::string appKey;
  /// The webOS package id, which the log stream and the control link name so
  /// `rn-webos` tells apart the builds on one TV. Empty in a config without it.
  std::string packageId;
  std::string bundleFile;
  std::optional<std::string> bundleUrl;
  std::optional<LogEndpoint> logEndpoint;
  /// Without it the app fills the screen, as on a television.
  std::optional<WindowConfig> window;
  /// Without it the app is installed by a window that is not its own.
  std::optional<InstallerConfig> installer;
  /// Without it the app never updates itself.
  std::optional<UpdatesConfig> updates;
  bool development;
  std::string resourceDir;
};

/// `react-native-webos.json` is missing, too large, or has a bad field, which the message names.
class HostConfigError : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

/// Reads and validates the config in `resourceDir`; throws HostConfigError naming the bad field.
HostConfig loadHostConfig(const std::string &resourceDir);

} // namespace rnwebos
