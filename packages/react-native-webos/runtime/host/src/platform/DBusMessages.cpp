#include "DBusMessages.h"

#include <optional>

namespace rnwebos {

namespace {

const char *signatureOf(const DBusValue &value) {
  struct Signature {
    const char *operator()(bool) const {
      return DBUS_TYPE_BOOLEAN_AS_STRING;
    }
    const char *operator()(std::int64_t) const {
      return DBUS_TYPE_INT64_AS_STRING;
    }
    const char *operator()(double) const {
      return DBUS_TYPE_DOUBLE_AS_STRING;
    }
    const char *operator()(const std::string &) const {
      return DBUS_TYPE_STRING_AS_STRING;
    }
    const char *operator()(const DBusPath &) const {
      return DBUS_TYPE_OBJECT_PATH_AS_STRING;
    }
    const char *operator()(const std::vector<std::string> &) const {
      return "as";
    }
    const char *operator()(const DBusDictionary &) const {
      return "a{sv}";
    }
  };
  return std::visit(Signature{}, value);
}

class Writer final {
 public:
  Writer(const DBusLibrary &dbus, DBusMessageIter &to) : dbus_(dbus), to_(to) {}

  void operator()(bool value) const {
    basic(DBUS_TYPE_BOOLEAN, dbus_bool_t{value ? 1U : 0U});
  }
  void operator()(std::int64_t value) const {
    basic(DBUS_TYPE_INT64, value);
  }
  void operator()(double value) const {
    basic(DBUS_TYPE_DOUBLE, value);
  }
  void operator()(const std::string &value) const {
    basic(DBUS_TYPE_STRING, value.c_str());
  }
  void operator()(const DBusPath &value) const {
    basic(DBUS_TYPE_OBJECT_PATH, value.path.c_str());
  }
  void operator()(const std::vector<std::string> &values) const {
    container(DBUS_TYPE_ARRAY, "s", [this, &values](DBusMessageIter &inside) {
      for (const auto &value : values) Writer(dbus_, inside)(value);
    });
  }
  void operator()(const DBusDictionary &entries) const {
    container(DBUS_TYPE_ARRAY, "{sv}", [this, &entries](DBusMessageIter &inside) {
      for (const auto &entry : entries) Writer(dbus_, inside).entry(entry);
    });
  }
  void variant(const DBusValue &value) const {
    container(DBUS_TYPE_VARIANT, signatureOf(value),
              [this, &value](DBusMessageIter &inside) { append(dbus_, inside, value); });
  }

 private:
  template <typename Value>
  void basic(int type, Value value) const {
    dbus_.appendBasic(&to_, type, &value);
  }
  template <typename Fill>
  void container(int type, const char *signature, Fill fill) const {
    DBusMessageIter inside;
    dbus_.openContainer(&to_, type, signature, &inside);
    fill(inside);
    dbus_.closeContainer(&to_, &inside);
  }
  void entry(const DBusEntry &entry) const {
    container(DBUS_TYPE_DICT_ENTRY, nullptr, [this, &entry](DBusMessageIter &inside) {
      Writer(dbus_, inside)(entry.name);
      appendVariant(dbus_, inside, entry.value);
    });
  }

  const DBusLibrary &dbus_;
  DBusMessageIter &to_;
};

template <typename Value>
Value basicAt(const DBusLibrary &dbus, DBusMessageIter &from) {
  Value value{};
  dbus.getBasic(&from, &value);
  return value;
}

std::optional<DBusValue> valueAt(const DBusLibrary &dbus, DBusMessageIter &from) {
  switch (dbus.argumentType(&from)) {
    case DBUS_TYPE_BOOLEAN:
      return basicAt<dbus_bool_t>(dbus, from) != 0;
    case DBUS_TYPE_INT64:
      return std::int64_t{basicAt<dbus_int64_t>(dbus, from)};
    case DBUS_TYPE_DOUBLE:
      return basicAt<double>(dbus, from);
    case DBUS_TYPE_STRING:
      return std::string(basicAt<const char *>(dbus, from));
    case DBUS_TYPE_OBJECT_PATH:
      return DBusPath{basicAt<const char *>(dbus, from)};
    default:
      return std::nullopt;
  }
}

} // namespace

std::vector<DBusValue> readArguments(const DBusLibrary &dbus, DBusMessage *message) {
  std::vector<DBusValue> arguments;
  DBusMessageIter from;
  if (dbus.iterate(message, &from) == 0) return arguments;
  while (auto value = valueAt(dbus, from)) {
    arguments.push_back(std::move(*value));
    dbus.next(&from);
  }
  return arguments;
}

void append(const DBusLibrary &dbus, DBusMessageIter &to, const DBusValue &value) {
  std::visit(Writer(dbus, to), value);
}

void appendVariant(const DBusLibrary &dbus, DBusMessageIter &to, const DBusValue &value) {
  Writer(dbus, to).variant(value);
}

} // namespace rnwebos
