#include "DBusObject.h"

#include "../logging/Log.h"
#include "../threading/ThreadName.h"
#include "DBusMessages.h"

#include <poll.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <format>
#include <string_view>
#include <utility>

namespace rnwebos {

namespace {

constexpr const char *kProperties = "org.freedesktop.DBus.Properties";

class Failure final {
 public:
  explicit Failure(const DBusLibrary &dbus) : dbus_(dbus) {
    dbus_.errorInit(&error_);
  }
  ~Failure() {
    dbus_.errorFree(&error_);
  }
  Failure(const Failure &) = delete;
  Failure &operator=(const Failure &) = delete;

  DBusError *get() {
    return &error_;
  }
  const char *message() const {
    return error_.message != nullptr ? error_.message : "no reason given";
  }

 private:
  const DBusLibrary &dbus_;
  DBusError error_{};
};

std::string textAt(const DBusObject::Arguments &arguments, std::size_t index) {
  const auto *text = index < arguments.size() ? std::get_if<std::string>(&arguments[index]) : nullptr;
  return text != nullptr ? *text : std::string();
}

} // namespace

/// This program's end of the session bus. The object's thread only.
class DBusObject::Connection final {
 public:
  Connection(const DBusLibrary &dbus, const std::string &path, const Members &members)
      : dbus_(dbus), path_(path), members_(members) {}
  ~Connection();
  Connection(const Connection &) = delete;
  Connection &operator=(const Connection &) = delete;

  bool open(const std::string &name);
  void send(const Signal &signal);
  /// Answers what has come; false once the bus is gone.
  bool answer();
  int descriptor() const;

 private:
  static DBusHandlerResult received(DBusConnection *connection, DBusMessage *message, void *self);
  bool take(const std::string &name, Failure &failure);
  bool answerCall(DBusMessage *call);
  bool answerProperties(DBusMessage *call, std::string_view member, const Arguments &arguments);
  void reply(DBusMessage *message);

  const DBusLibrary &dbus_;
  const std::string &path_;
  const Members &members_;
  DBusConnection *bus_{nullptr};
};

DBusObject::Connection::~Connection() {
  if (bus_ == nullptr) return;
  dbus_.flush(bus_);
  dbus_.close(bus_);
  dbus_.unref(bus_);
}

bool DBusObject::Connection::open(const std::string &name) {
  Failure failure(dbus_);
  bus_ = dbus_.busGetPrivate(DBUS_BUS_SESSION, failure.get());
  if (bus_ == nullptr) {
    log(LogLevel::Info, std::format("The desktop does not show what plays: {}", failure.message()));
    return false;
  }
  dbus_.exitOnDisconnect(bus_, 0);
  dbus_.addFilter(bus_, received, this, nullptr);
  if (take(name, failure) || take(std::format("{}.instance{}", name, getpid()), failure)) return true;
  log(LogLevel::Warning, std::format("The desktop does not show what plays, {} is refused: {}", name, failure.message()));
  return false;
}

bool DBusObject::Connection::take(const std::string &name, Failure &failure) {
  return dbus_.busRequestName(bus_, name.c_str(), DBUS_NAME_FLAG_DO_NOT_QUEUE, failure.get()) ==
         DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER;
}

int DBusObject::Connection::descriptor() const {
  int descriptor = -1;
  dbus_.descriptorOf(bus_, &descriptor);
  return descriptor;
}

bool DBusObject::Connection::answer() {
  dbus_.readWrite(bus_, 0);
  while (dbus_.dispatch(bus_) == DBUS_DISPATCH_DATA_REMAINS) continue;
  dbus_.flush(bus_);
  return dbus_.isConnected(bus_) != 0;
}

void DBusObject::Connection::send(const Signal &signal) {
  auto *message = dbus_.newSignal(path_.c_str(), signal.interface.c_str(), signal.member.c_str());
  DBusMessageIter to;
  dbus_.iterateAppend(message, &to);
  for (const auto &argument : signal.arguments) append(dbus_, to, argument);
  reply(message);
}

void DBusObject::Connection::reply(DBusMessage *message) {
  dbus_.send(bus_, message, nullptr);
  dbus_.messageUnref(message);
}

// What nothing here answers gets the error libdbus itself sends.
DBusHandlerResult DBusObject::Connection::received(DBusConnection *, DBusMessage *message, void *self) {
  auto &connection = *static_cast<Connection *>(self);
  const bool isCall = connection.dbus_.typeOf(message) == DBUS_MESSAGE_TYPE_METHOD_CALL;
  return isCall && connection.answerCall(message) ? DBUS_HANDLER_RESULT_HANDLED : DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
}

bool DBusObject::Connection::answerCall(DBusMessage *call) {
  const char *path = dbus_.pathOf(call);
  const char *interface = dbus_.interfaceOf(call);
  if (path == nullptr || path != path_ || interface == nullptr) return false;
  const std::string member = dbus_.memberOf(call);
  const auto arguments = readArguments(dbus_, call);
  if (interface == std::string_view(kProperties)) return answerProperties(call, member, arguments);
  if (!members_.call(interface, member, arguments)) return false;
  reply(dbus_.newReturn(call));
  return true;
}

bool DBusObject::Connection::answerProperties(DBusMessage *call, std::string_view member, const Arguments &arguments) {
  const auto properties = members_.properties(textAt(arguments, 0));
  auto *answer = dbus_.newReturn(call);
  DBusMessageIter to;
  dbus_.iterateAppend(answer, &to);
  if (member == "GetAll") {
    append(dbus_, to, properties);
    reply(answer);
    return true;
  }
  if (const auto found = std::ranges::find(properties, textAt(arguments, 1), &DBusEntry::name);
      member == "Get" && found != properties.end()) {
    appendVariant(dbus_, to, found->value);
    reply(answer);
    return true;
  }
  dbus_.messageUnref(answer);
  return false;
}

DBusObject::DBusObject(std::string name, std::string path, Members members)
    : name_(std::move(name)),
      path_(std::move(path)),
      members_(std::move(members)),
      thread_([this](const std::stop_token &stop) { run(stop); }) {}

DBusObject::~DBusObject() {
  thread_.request_stop();
  waker_.wake();
}

void DBusObject::emit(std::string interface, std::string member, Arguments arguments) {
  {
    const std::scoped_lock lock(mutex_);
    signals_.emplace_back(std::move(interface), std::move(member), std::move(arguments));
  }
  waker_.wake();
}

void DBusObject::propertiesChanged(const std::string &interface, DBusDictionary changed) {
  emit(kProperties, "PropertiesChanged", {interface, std::move(changed), std::vector<std::string>()});
}

std::vector<DBusObject::Signal> DBusObject::takeSignals() {
  const std::scoped_lock lock(mutex_);
  return std::exchange(signals_, {});
}

void DBusObject::run(const std::stop_token &stop) {
  nameThisThread("rn-dbus");
  const auto *dbus = dbusLibrary();
  if (dbus == nullptr) return;
  Connection connection(*dbus, path_, members_);
  if (!connection.open(name_)) return;
  std::array<pollfd, 2> ready{{{connection.descriptor(), POLLIN, 0}, {waker_.descriptor(), POLLIN, 0}}};
  while (!stop.stop_requested()) {
    for (const auto &signal : takeSignals()) connection.send(signal);
    if (!connection.answer()) return;
    poll(ready.data(), ready.size(), -1);
    waker_.reset();
  }
}

} // namespace rnwebos
