#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>

// The calls of runtime/linux/older_glibc.c, by the names newer headers give them.
extern "C" {
std::size_t strlcpy(char *target, const char *source, std::size_t size) noexcept;
std::size_t strlcat(char *target, const char *source, std::size_t size) noexcept;
std::uint32_t arc4random() noexcept;
long long __isoc23_strtoll(const char *text, char **end, int base) noexcept;
int __isoc23_sscanf(const char *text, const char *format, ...) noexcept;
}

using namespace std::string_view_literals;

TEST_CASE("a copy that is too long is cut, ended, and says how long it was") {
  std::array<char, 5> target{};

  CHECK(strlcpy(target.data(), "films", target.size()) == 5);
  CHECK(target.data() == "film"sv);
  CHECK(strlcpy(target.data(), "a", target.size()) == 1);
  CHECK(target.data() == "a"sv);
}

TEST_CASE("a text is added as far as there is room") {
  std::array<char, 6> target{'a', 'b'};

  CHECK(strlcat(target.data(), "cd", target.size()) == 4);
  CHECK(strlcat(target.data(), "efg", target.size()) == 7);
  CHECK(target.data() == "abcde"sv);
  CHECK(strlcat(target.data(), "x", 2) == 3);
}

TEST_CASE("numbers are read as before C23") {
  char *end = nullptr;
  int hours = 0;
  int minutes = 0;

  CHECK(__isoc23_strtoll("-42 min", &end, 10) == -42);
  CHECK(end == " min"sv);
  CHECK(__isoc23_sscanf("12:34", "%d:%d", &hours, &minutes) == 2);
  CHECK(hours * 60 + minutes == 754);
}

TEST_CASE("a remainder keeps the sign of what is divided") {
  volatile double value = -7.5;
  volatile float shorter = 7.5F;

  CHECK(std::fmod(value, 2.0) == -1.5);
  CHECK(std::fmod(shorter, 2.0F) == 1.5F);
}

TEST_CASE("random numbers differ from one to the next") {
  const std::uint64_t first = (std::uint64_t{arc4random()} << 32) | arc4random();
  const std::uint64_t second = (std::uint64_t{arc4random()} << 32) | arc4random();

  CHECK(first != second);
}
