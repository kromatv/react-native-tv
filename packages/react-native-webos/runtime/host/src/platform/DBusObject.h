#pragma once

#include "../threading/ThreadWaker.h"
#include "DBusValue.h"

#include <functional>
#include <mutex>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

namespace rnwebos {

/// An object this program shows the others of its user's session, on a
/// connection and a thread of its own, for as long as this lives. A desktop
/// with no session bus is only logged.
class DBusObject final {
 public:
  /// What a call of `member` is given, those of the types in DBusValue.
  using Arguments = std::vector<DBusValue>;

  /// Both run on the object's thread.
  struct Members {
    /// The properties of `interface`, none for one this object has not.
    std::function<DBusDictionary(const std::string &interface)> properties;
    /// False when `interface` has no such member.
    std::function<bool(const std::string &interface, const std::string &member, const Arguments &arguments)> call;
  };

  /// `name` is the one it is found by; a second copy of the program has a number after it.
  DBusObject(std::string name, std::string path, Members members);
  ~DBusObject();

  DBusObject(const DBusObject &) = delete;
  DBusObject &operator=(const DBusObject &) = delete;

  void emit(std::string interface, std::string member, Arguments arguments);
  /// Tells who watches `interface` that `changed` have new values.
  void propertiesChanged(const std::string &interface, DBusDictionary changed);

 private:
  struct Signal {
    std::string interface;
    std::string member;
    Arguments arguments;
  };
  class Connection;

  void run(const std::stop_token &stop);
  std::vector<Signal> takeSignals();

  const std::string name_;
  const std::string path_;
  const Members members_;
  const ThreadWaker waker_;
  std::mutex mutex_;
  std::vector<Signal> signals_;
  std::jthread thread_;
};

} // namespace rnwebos
