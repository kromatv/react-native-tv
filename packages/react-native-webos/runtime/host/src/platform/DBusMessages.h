#pragma once

#include "DBusLibrary.h"
#include "DBusValue.h"

#include <vector>

namespace rnwebos {

/// The arguments of `message` that DBusValue has a type for, up to the first it has none for.
std::vector<DBusValue> readArguments(const DBusLibrary &dbus, DBusMessage *message);

/// Writes `value` as it is, and as the variant a property is answered in.
void append(const DBusLibrary &dbus, DBusMessageIter &to, const DBusValue &value);
void appendVariant(const DBusLibrary &dbus, DBusMessageIter &to, const DBusValue &value);

} // namespace rnwebos
