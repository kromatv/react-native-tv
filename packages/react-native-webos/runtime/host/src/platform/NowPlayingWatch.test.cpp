#include "NowPlayingWatch.h"

#include "../threading/MainLoop.test.h"

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace rnwebos {

namespace {

using namespace std::chrono_literals;

struct FakeSession final : MediaSession {
  std::optional<NowPlaying> nowPlaying() const override {
    return film;
  }
  bool isPlaying() const override {
    return film && film->playing;
  }
  bool staysActiveInBackground() const override {
    return true;
  }
  void play() override {
    asked.emplace_back("play");
  }
  void pause() override {
    asked.emplace_back("pause");
  }
  void restart() override {}
  void seekBy(double seconds) override {
    asked.push_back("by " + std::to_string(static_cast<int>(seconds)));
  }
  void seekTo(double seconds) override {
    asked.push_back("to " + std::to_string(static_cast<int>(seconds)));
  }
  bool setSubtitlesEnabled(bool) override {
    return false;
  }

  std::optional<NowPlaying> film;
  std::vector<std::string> asked;
};

struct Desktop {
  struct FakePanel final : NowPlayingPanel {
    explicit FakePanel(Desktop &desktop) : desktop(desktop) {}
    void show(const NowPlaying &film, const std::filesystem::path &artwork) override {
      desktop.shown.push_back(film.title + (film.playing ? " plays" : " waits") + " " + artwork.filename().string());
    }
    void clear() override {
      desktop.shown.emplace_back("nothing");
    }
    Desktop &desktop;
  };

  void changed() const {
    mediaSessionChanged();
    mainLoop.runFor(20ms);
  }

  const testing::MainLoopScope mainLoop;
  std::vector<std::string> shown;
  std::vector<std::string> fetched;
  NowPlayingPanel::Buttons buttons;
  const std::shared_ptr<FakeSession> session = std::make_shared<FakeSession>();
  NowPlayingWatch watch{"/cache",
                        [this](NowPlayingPanel::Buttons given) {
                          buttons = std::move(given);
                          return std::make_unique<FakePanel>(*this);
                        },
                        [this](const std::string &url, const std::filesystem::path &, const std::stop_token &) {
                          if (url == "broken") throw std::runtime_error("no such picture");
                          fetched.push_back(url);
                        }};
};

} // namespace

TEST_CASE_FIXTURE(Desktop, "the panel shows a film once, then its picture, then what changes") {
  addMediaSession(session);
  session->film = NowPlaying{.title = "Sintel", .artwork = "sintel.jpg", .playing = true};
  mediaSessionChanged();
  changed();
  session->film->playing = false;
  changed();

  CHECK(fetched == std::vector<std::string>{"sintel.jpg"});
  CHECK(shown == std::vector<std::string>{"Sintel plays ", "Sintel plays now-playing-1.png", "Sintel waits now-playing-1.png"});
}

TEST_CASE_FIXTURE(Desktop, "the next film's picture is in another file, and one that is not found leaves none") {
  addMediaSession(session);
  for (const auto *artwork : {"one.jpg", "two.jpg", "broken"}) {
    session->film = NowPlaying{.title = "Film", .artwork = artwork, .playing = true};
    changed();
  }

  CHECK(shown == std::vector<std::string>{"Film plays ", "Film plays now-playing-1.png", "Film plays ",
                                          "Film plays now-playing-2.png", "Film plays ", "Film plays "});
}

TEST_CASE_FIXTURE(Desktop, "a player the app shows nowhere never makes the panel, and one it hides leaves it") {
  addMediaSession(session);
  changed();
  CHECK_FALSE(buttons.play);

  session->film = NowPlaying{.title = "Sintel"};
  changed();
  session->film.reset();
  changed();
  changed();

  CHECK(shown == std::vector<std::string>{"Sintel waits ", "nothing"});
}

TEST_CASE_FIXTURE(Desktop, "the panel's buttons move the film it shows") {
  addMediaSession(session);
  session->film = NowPlaying{.title = "Sintel", .playing = true};
  changed();

  buttons.toggle();
  buttons.play();
  buttons.pause();
  buttons.seekBy(-10);
  buttons.seekTo(90);
  session->film.reset();
  buttons.play();

  CHECK(session->asked == std::vector<std::string>{"pause", "play", "pause", "by -10", "to 90"});
}

} // namespace rnwebos
