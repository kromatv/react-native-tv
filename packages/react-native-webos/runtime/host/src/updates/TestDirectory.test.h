#pragma once

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

namespace rnwebos::testing {

/// An empty directory for one test, removed after it.
class TestDirectory {
 public:
  TestDirectory() {
    std::filesystem::remove_all(path);
    std::filesystem::create_directories(path);
  }
  ~TestDirectory() { std::filesystem::remove_all(path); }
  TestDirectory(const TestDirectory &) = delete;
  TestDirectory &operator=(const TestDirectory &) = delete;

  std::filesystem::path write(std::string_view name, std::string_view content) const {
    const auto file = path / name;
    std::ofstream(file, std::ios::binary) << content;
    return file;
  }

  static std::string read(const std::filesystem::path &file) {
    std::ostringstream content;
    content << std::ifstream(file, std::ios::binary).rdbuf();
    return content.str();
  }

  const std::filesystem::path path{std::filesystem::temp_directory_path() / "rn-webos-updates-test"};
};

} // namespace rnwebos::testing
