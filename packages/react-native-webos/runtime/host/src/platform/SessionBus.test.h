#pragma once

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>

namespace rnwebos::testing {

/// A program and what it prints, ended with this.
class Program final {
 public:
  explicit Program(const std::string &command)
      : output_(popen(("echo $$; exec " + command).c_str(), "r")), process_(std::stoi(readLine())) {}
  ~Program() {
    kill(process_, SIGTERM);
  }
  Program(const Program &) = delete;
  Program &operator=(const Program &) = delete;

  std::string readLine() const {
    std::string line;
    for (int next = fgetc(output_.get()); next != EOF && next != '\n'; next = fgetc(output_.get())) {
      line.push_back(static_cast<char>(next));
    }
    return line;
  }

  /// What it prints up to the line with `text`.
  std::string readUntil(const std::string &text) const {
    std::string read;
    while (!ended() && read.find(text) == std::string::npos) read += readLine() + "\n";
    return read;
  }

  std::string readAll() const {
    std::string read;
    while (!ended()) read += readLine() + "\n";
    return read;
  }

 private:
  struct Close {
    void operator()(FILE *output) const {
      pclose(output);
    }
  };

  bool ended() const {
    return feof(output_.get()) != 0;
  }

  const std::unique_ptr<FILE, Close> output_;
  const pid_t process_;
};

/// A session bus of the tests' own. libdbus keeps the address of the first one
/// it meets, so there is one for the whole test binary.
class SessionBus final {
 public:
  static const SessionBus &get() {
    static const SessionBus bus;
    return bus;
  }

  SessionBus(const SessionBus &) = delete;
  SessionBus &operator=(const SessionBus &) = delete;

  std::string call(const std::string &name, const std::string &member, const std::string &arguments = "") const {
    const Program send("dbus-send --session --print-reply --reply-timeout=2000 --dest=" + name +
                       " /org/mpris/MediaPlayer2 " + member + " " + arguments + " 2>&1");
    return send.readAll();
  }

 private:
  SessionBus() {
    const auto address = daemon_.readLine();
    if (address.empty()) throw std::runtime_error("the tests of the session bus need dbus-daemon");
    setenv("DBUS_SESSION_BUS_ADDRESS", address.c_str(), 1);
  }

  const Program daemon_{"dbus-daemon --session --nofork --print-address"};
};

} // namespace rnwebos::testing
