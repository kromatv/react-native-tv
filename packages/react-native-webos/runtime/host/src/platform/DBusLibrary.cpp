#include "DBusLibrary.h"

#include <dlfcn.h>

#include <bit>

namespace rnwebos {

namespace {

class Loader final {
 public:
  explicit Loader(void *library) : library_(library) {}

  template <typename Function>
  Loader &bind(const char *name, Function &function) {
    function = std::bit_cast<Function>(dlsym(library_, name));
    complete_ = complete_ && function != nullptr;
    return *this;
  }

  bool complete() const {
    return complete_;
  }

 private:
  void *const library_;
  bool complete_{true};
};

void bindConnection(Loader &loader, DBusConnectionCalls &dbus) {
  loader.bind("dbus_bus_get_private", dbus.busGetPrivate)
      .bind("dbus_bus_request_name", dbus.busRequestName)
      .bind("dbus_connection_add_filter", dbus.addFilter)
      .bind("dbus_connection_close", dbus.close)
      .bind("dbus_connection_dispatch", dbus.dispatch)
      .bind("dbus_connection_flush", dbus.flush)
      .bind("dbus_connection_get_is_connected", dbus.isConnected)
      .bind("dbus_connection_get_unix_fd", dbus.descriptorOf)
      .bind("dbus_connection_read_write", dbus.readWrite)
      .bind("dbus_connection_send", dbus.send)
      .bind("dbus_connection_set_exit_on_disconnect", dbus.exitOnDisconnect)
      .bind("dbus_connection_unref", dbus.unref)
      .bind("dbus_error_free", dbus.errorFree)
      .bind("dbus_error_init", dbus.errorInit);
}

void bindMessages(Loader &loader, DBusMessageCalls &dbus) {
  loader.bind("dbus_message_get_interface", dbus.interfaceOf)
      .bind("dbus_message_get_member", dbus.memberOf)
      .bind("dbus_message_get_path", dbus.pathOf)
      .bind("dbus_message_get_type", dbus.typeOf)
      .bind("dbus_message_iter_append_basic", dbus.appendBasic)
      .bind("dbus_message_iter_close_container", dbus.closeContainer)
      .bind("dbus_message_iter_get_arg_type", dbus.argumentType)
      .bind("dbus_message_iter_get_basic", dbus.getBasic)
      .bind("dbus_message_iter_init", dbus.iterate)
      .bind("dbus_message_iter_init_append", dbus.iterateAppend)
      .bind("dbus_message_iter_next", dbus.next)
      .bind("dbus_message_iter_open_container", dbus.openContainer)
      .bind("dbus_message_new_error", dbus.newError)
      .bind("dbus_message_new_method_return", dbus.newReturn)
      .bind("dbus_message_new_signal", dbus.newSignal)
      .bind("dbus_message_unref", dbus.messageUnref);
}

const DBusLibrary *load() {
  void *library = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_LOCAL);
  if (library == nullptr) return nullptr;
  static DBusLibrary dbus;
  Loader loader(library);
  bindConnection(loader, dbus);
  bindMessages(loader, dbus);
  return loader.complete() ? &dbus : nullptr;
}

} // namespace

const DBusLibrary *dbusLibrary() {
  static const DBusLibrary *const library = load();
  return library;
}

} // namespace rnwebos
