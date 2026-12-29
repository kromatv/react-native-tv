#include "Computer.h"

#include <windows.h>

#include <array>
#include <cstdlib>
#include <format>
#include <string_view>

namespace rnwebos {

namespace {

constexpr const char *kFirmware = "HARDWARE\\DESCRIPTION\\System\\BIOS";
constexpr const char *kWindows = "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";

// Windows 11 still calls itself 10.0, and is told by its build
// (docs/reference/windows-computer.md, section 1).
constexpr int kFirstBuildOfWindows11 = 22'000;

// What firmware nobody filled in answers.
constexpr std::array<std::string_view, 5> kBlanks{
    "", "System Product Name", "To Be Filled By O.E.M.", "Default string", "System manufacturer"};

std::string registryText(const char *key, const char *value) {
  std::array<char, 256> text{};
  auto size = static_cast<DWORD>(text.size());
  if (RegGetValueA(HKEY_LOCAL_MACHINE, key, value, RRF_RT_REG_SZ, nullptr, text.data(), &size) != ERROR_SUCCESS) return {};
  std::string found(text.data());
  while (!found.empty() && found.back() == ' ') found.pop_back();
  return found;
}

std::string firmwareName(const char *value, std::string_view fallback) {
  auto name = registryText(kFirmware, value);
  for (const auto blank : kBlanks) {
    if (name == blank) return std::string(fallback);
  }
  return name;
}

std::string systemVersion() {
  const auto build = registryText(kWindows, "CurrentBuildNumber");
  const int number = std::atoi(build.c_str());
  return std::format("{}.0.{}", number >= kFirstBuildOfWindows11 ? 11 : 10, number);
}

std::string givenName() {
  std::array<char, 256> name{};
  auto size = static_cast<DWORD>(name.size());
  return GetComputerNameExA(ComputerNamePhysicalDnsHostname, name.data(), &size) != FALSE ? std::string(name.data()) : "";
}

} // namespace

Computer readComputer(const std::filesystem::path & /*root*/) {
  return {
      .maker = firmwareName("SystemManufacturer", "Windows"),
      .model = firmwareName("SystemProductName", "Windows PC"),
      .name = givenName(),
      .system = "Windows",
      .systemVersion = systemVersion(),
  };
}

} // namespace rnwebos
