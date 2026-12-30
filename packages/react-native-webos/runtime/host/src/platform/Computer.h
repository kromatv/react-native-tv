#pragma once

#include <filesystem>
#include <string>

namespace rnwebos {

/// What a computer says of itself.
struct Computer {
  /// Who made it, such as `Valve`; its system when it does not say.
  std::string maker;
  /// What it is sold as, such as `Steam Deck`; `Linux PC` or `Windows PC` when it does not say.
  std::string model;
  /// What its owner named it; empty where that says less than the model.
  std::string name;
  /// The system it runs, such as `SteamOS`, and its version, such as `3.8.28`.
  std::string system;
  std::string systemVersion;
};

/// Reads the firmware's names and the system's own; on Linux under `root`, which only a test changes.
Computer readComputer(const std::filesystem::path &root = "/");

} // namespace rnwebos
