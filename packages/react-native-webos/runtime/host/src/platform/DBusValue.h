#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace rnwebos {

struct DBusEntry;

/// The path of an object on the bus, which D-Bus tells apart from a text.
struct DBusPath {
  std::string path;
  bool operator==(const DBusPath &) const = default;
};

/// Values by name: D-Bus's `a{sv}`.
using DBusDictionary = std::vector<DBusEntry>;

/// What a property or an argument holds, of the types MPRIS uses.
using DBusValue =
    std::variant<bool, std::int64_t, double, std::string, DBusPath, std::vector<std::string>, DBusDictionary>;

struct DBusEntry {
  std::string name;
  DBusValue value;
  bool operator==(const DBusEntry &) const = default;
};

} // namespace rnwebos
