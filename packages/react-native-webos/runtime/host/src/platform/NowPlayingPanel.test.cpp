#include "NowPlayingPanel.h"

#include "../threading/MainLoop.test.h"
#include "SessionBus.test.h"

#include <SDL3/SDL_hints.h>
#include <doctest/doctest.h>

#include <unistd.h>

#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace rnwebos {

namespace {

using namespace std::chrono_literals;

const std::string kName = "org.mpris.MediaPlayer2.tv.example";
const std::string kPlayer = "org.mpris.MediaPlayer2.Player";
const std::string kGetAll = "org.freedesktop.DBus.Properties.GetAll";
const std::string kGet = "org.freedesktop.DBus.Properties.Get";

NowPlaying filmAt(double position) {
  return {.title = "Nosferatu", .artist = "Murnau", .artwork = "", .position = position, .duration = 5'400, .rate = 1, .playing = true};
}

/// The panel of an app, and what its buttons were asked.
class Desktop final {
 public:
  Desktop() {
    SDL_SetHint(SDL_HINT_APP_ID, "tv.example");
    SDL_SetHint(SDL_HINT_APP_NAME, "Example");
    panel = NowPlayingPanel::ofThisComputer({
        .play = [this] { asked.emplace_back("play"); },
        .pause = [this] { asked.emplace_back("pause"); },
        .toggle = [this] { asked.emplace_back("toggle"); },
        .seekBy = [this](double seconds) { asked.push_back("by " + std::to_string(static_cast<int>(seconds))); },
        .seekTo = [this](double seconds) { asked.push_back("to " + std::to_string(static_cast<int>(seconds))); },
    });
  }

  void show(double position) {
    panel->show(filmAt(position), "/tmp/picture of it.png");
  }

  /// Waits until the panel's thread has its name on the bus.
  std::string readPlayer(const std::string &name = kName) const {
    std::string player;
    for (int attempt = 0; attempt < 100 && player.find("PlaybackStatus") == std::string::npos; ++attempt) {
      std::this_thread::sleep_for(10ms);
      player = bus.call(name, kGetAll, "string:" + kPlayer);
    }
    return player;
  }

  std::string press(const std::string &button, const std::string &arguments = "") const {
    return bus.call(kName, kPlayer + "." + button, arguments);
  }

  const testing::SessionBus &bus{testing::SessionBus::get()};
  std::vector<std::string> asked;
  const testing::MainLoopScope loop;
  std::unique_ptr<NowPlayingPanel> panel;
};

bool has(const std::string &text, const std::string &part) {
  return text.find(part) != std::string::npos;
}

} // namespace

TEST_CASE("a Linux desktop reads the film that plays") {
  Desktop desktop;

  desktop.show(12);
  const auto player = desktop.readPlayer();

  CHECK(has(player, "\"Playing\""));
  CHECK(has(player, "\"Nosferatu\""));
  CHECK(has(player, "string \"Murnau\""));
  CHECK(has(player, "object path \"/film/1\""));
  CHECK(has(player, "int64 5400000000"));
  CHECK(has(player, "file:///tmp/picture%20of%20it.png"));
}

TEST_CASE("a Linux desktop reads one property at a time, and which app plays") {
  Desktop desktop;
  desktop.show(12);
  desktop.readPlayer();

  CHECK(has(desktop.bus.call(kName, kGet, "string:" + kPlayer + " string:CanSeek"), "boolean true"));
  CHECK(has(desktop.bus.call(kName, kGet, "string:org.mpris.MediaPlayer2 string:Identity"), "\"Example\""));
  CHECK(has(desktop.bus.call(kName, kGet, "string:" + kPlayer + " string:Nothing"), "UnknownMethod"));
  CHECK_FALSE(has(desktop.bus.call(kName, kGetAll, "string:tv.example.Other"), "string"));
}

TEST_CASE("the buttons of a Linux desktop move the film") {
  Desktop desktop;
  desktop.show(12);
  desktop.readPlayer();

  desktop.press("Play");
  desktop.press("Pause");
  desktop.press("Stop");
  desktop.press("PlayPause");
  desktop.press("Seek", "int64:-10000000");
  desktop.press("SetPosition", "objpath:/film/1 int64:90000000");
  desktop.loop.runFor(20ms);

  CHECK(desktop.asked == std::vector<std::string>{"play", "pause", "pause", "toggle", "by -10", "to 90"});
}

TEST_CASE("a place of another film, or outside of this one, moves nothing") {
  Desktop desktop;
  desktop.show(12);
  desktop.readPlayer();

  desktop.press("SetPosition", "objpath:/film/7 int64:90000000");
  desktop.press("SetPosition", "objpath:/film/1 int64:9000000000");
  desktop.press("Next");
  desktop.loop.runFor(20ms);

  CHECK(desktop.asked.empty());
}

TEST_CASE("a call a player does not have is refused") {
  Desktop desktop;
  desktop.show(12);
  desktop.readPlayer();

  CHECK(has(desktop.press("Dance"), "UnknownMethod"));
  CHECK(has(desktop.press("Dance", "int64:3"), "UnknownMethod"));
  CHECK(has(desktop.press("Seek", "string:far"), "UnknownMethod"));
  CHECK(has(desktop.bus.call(kName, "org.mpris.MediaPlayer2.Raise"), "UnknownMethod"));
}

TEST_CASE("a Linux desktop hears of a film that jumps and of the next one") {
  Desktop desktop;
  desktop.show(12);
  desktop.readPlayer();
  const testing::Program monitor("dbus-monitor --session \"type='signal',path='/org/mpris/MediaPlayer2'\"");
  monitor.readUntil("member=NameLost");

  desktop.show(900);
  const auto jump = monitor.readUntil("int64 900000000");
  auto next = filmAt(0);
  next.title = "Metropolis";
  desktop.panel->show(next, "");
  const auto changed = monitor.readUntil("Metropolis");

  CHECK(has(jump, "member=Seeked"));
  CHECK(has(changed, "member=PropertiesChanged"));
  CHECK(has(changed, "/film/2"));
}

TEST_CASE("a film that ended is no longer on the desktop") {
  Desktop desktop;
  desktop.show(12);
  desktop.readPlayer();

  desktop.panel->clear();

  CHECK(has(desktop.press("Play"), "ServiceUnknown"));
}

TEST_CASE("a second copy of the app is a player of its own") {
  Desktop first;
  first.show(12);
  first.readPlayer();
  Desktop second;

  second.show(40);

  CHECK(has(second.readPlayer(kName + ".instance" + std::to_string(getpid())), "\"Playing\""));
}

} // namespace rnwebos
