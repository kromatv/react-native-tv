#pragma once

#include <dbus/dbus.h>

namespace rnwebos {

/// The calls of libdbus-1 on a connection to a bus, and on the errors it gives.
struct DBusConnectionCalls {
  decltype(&dbus_bus_get_private) busGetPrivate{nullptr};
  decltype(&dbus_bus_request_name) busRequestName{nullptr};
  decltype(&dbus_connection_add_filter) addFilter{nullptr};
  decltype(&dbus_connection_close) close{nullptr};
  decltype(&dbus_connection_dispatch) dispatch{nullptr};
  decltype(&dbus_connection_flush) flush{nullptr};
  decltype(&dbus_connection_get_is_connected) isConnected{nullptr};
  decltype(&dbus_connection_get_unix_fd) descriptorOf{nullptr};
  decltype(&dbus_connection_read_write) readWrite{nullptr};
  decltype(&dbus_connection_send) send{nullptr};
  decltype(&dbus_connection_set_exit_on_disconnect) exitOnDisconnect{nullptr};
  decltype(&dbus_connection_unref) unref{nullptr};
  decltype(&dbus_error_free) errorFree{nullptr};
  decltype(&dbus_error_init) errorInit{nullptr};
};

/// The calls of libdbus-1 on one message.
struct DBusMessageCalls {
  decltype(&dbus_message_get_interface) interfaceOf{nullptr};
  decltype(&dbus_message_get_member) memberOf{nullptr};
  decltype(&dbus_message_get_path) pathOf{nullptr};
  decltype(&dbus_message_get_type) typeOf{nullptr};
  decltype(&dbus_message_iter_append_basic) appendBasic{nullptr};
  decltype(&dbus_message_iter_close_container) closeContainer{nullptr};
  decltype(&dbus_message_iter_get_arg_type) argumentType{nullptr};
  decltype(&dbus_message_iter_get_basic) getBasic{nullptr};
  decltype(&dbus_message_iter_init) iterate{nullptr};
  decltype(&dbus_message_iter_init_append) iterateAppend{nullptr};
  decltype(&dbus_message_iter_next) next{nullptr};
  decltype(&dbus_message_iter_open_container) openContainer{nullptr};
  decltype(&dbus_message_new_error) newError{nullptr};
  decltype(&dbus_message_new_method_return) newReturn{nullptr};
  decltype(&dbus_message_new_signal) newSignal{nullptr};
  decltype(&dbus_message_unref) messageUnref{nullptr};
};

/// The calls of the desktop's own libdbus-1 this program makes, opened and never linked.
struct DBusLibrary : DBusConnectionCalls, DBusMessageCalls {};

/// Null where the desktop has none, or an older one without a call above.
const DBusLibrary *dbusLibrary();

} // namespace rnwebos
