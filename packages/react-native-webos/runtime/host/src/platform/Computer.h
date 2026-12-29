#pragma once

#include <filesystem>
#include <string>

namespace rnwebos {

/// What a Linux computer says of itself.
struct Computer {
  /// Who made it, such as `Valve`; `Linux` when it does not say.
  std::string maker;
  /// What its owner calls it, such as `Steam Deck`; `Linux PC` when it does not say.
  std::string model;
  /// The system it runs, such as `SteamOS`, and its version, such as `3.8.28`.
  std::string system;
  std::string systemVersion;
};

/// Reads the firmware's names and the system's own under `root`, which only a test changes.
Computer readComputer(const std::filesystem::path &root = "/");

} // namespace rnwebos
