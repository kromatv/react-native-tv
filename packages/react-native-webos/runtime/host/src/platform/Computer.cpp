#include "Computer.h"

#include <array>
#include <fstream>
#include <string_view>
#include <utility>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;

// Valve's machines give their code names (docs/reference/steam-deck.md, section 1).
constexpr std::array<std::pair<std::string_view, std::string_view>, 3> kValveNames{{
    {"Jupiter", "Steam Deck"},
    {"Galileo", "Steam Deck OLED"},
    {"Fremont", "Steam Machine"},
}};

// What firmware nobody filled in answers.
constexpr std::array<std::string_view, 5> kBlanks{
    "", "System Product Name", "To Be Filled By O.E.M.", "Default string", "System manufacturer"};

std::string firstLine(const fs::path &file) {
  std::ifstream stream(file);
  std::string line;
  std::getline(stream, line);
  while (!line.empty() && (line.back() == ' ' || line.back() == '\n')) line.pop_back();
  return line;
}

std::string firmwareName(const fs::path &root, const char *field, std::string_view fallback) {
  auto name = firstLine(root / "sys/class/dmi/id" / field);
  for (const auto blank : kBlanks) {
    if (name == blank) return std::string(fallback);
  }
  return name;
}

std::string marketName(std::string model) {
  for (const auto &[code, name] : kValveNames) {
    if (model == code) return std::string(name);
  }
  return model;
}

/// The value of `key` in an os-release file, without its quotes.
std::string releaseField(const fs::path &file, std::string_view key) {
  std::ifstream stream(file);
  for (std::string line; std::getline(stream, line);) {
    if (!line.starts_with(key) || line.size() <= key.size() || line[key.size()] != '=') continue;
    auto value = line.substr(key.size() + 1);
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') value = value.substr(1, value.size() - 2);
    return value;
  }
  return {};
}

} // namespace

Computer readComputer(const fs::path &root) {
  // A Flatpak sees its runtime's own file, and the computer's under /run/host.
  std::error_code error;
  const auto host = root / "run/host/os-release";
  const auto release = fs::exists(host, error) ? host : root / "etc/os-release";
  auto system = releaseField(release, "NAME");
  return {
      .maker = firmwareName(root, "sys_vendor", "Linux"),
      .model = marketName(firmwareName(root, "product_name", "Linux PC")),
      .name = {},
      .system = system.empty() ? "Linux" : std::move(system),
      .systemVersion = releaseField(release, "VERSION_ID"),
  };
}

} // namespace rnwebos
