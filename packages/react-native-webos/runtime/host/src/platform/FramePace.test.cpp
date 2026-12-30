#include "FramePace.h"

#include "../threading/MainLoop.test.h"
#include "../tv/MediaSessions.h"

#include <doctest/doctest.h>

#include <SDL3/SDL_events.h>

#include <chrono>
#include <memory>

namespace rnwebos {

namespace {

using namespace std::chrono_literals;
using Clock = MainLoop::Clock;

constexpr Clock::duration kRefresh120 = std::chrono::nanoseconds(8'333'333);

class Film final : public MediaSession {
 public:
  bool isPlaying() const override {
    return playing;
  }
  bool staysActiveInBackground() const override {
    return true;
  }
  void play() override {
    playing = true;
  }
  void pause() override {
    playing = false;
  }
  void restart() override {}
  void seekBy(double) override {}
  void seekTo(double) override {}
  bool setSubtitlesEnabled(bool) override {
    return false;
  }

  bool playing{true};
};

struct Pace {
  void handle(std::uint32_t type) {
    SDL_Event event{};
    event.type = type;
    pace.handleEvent(event);
  }

  Clock::duration atRest(Clock::duration refresh) const {
    return pace.period(refresh, Clock::now() + 3s);
  }

  const testing::MainLoopScope mainLoop;
  bool outOfSight{false};
  FramePace pace{[this] { return outOfSight; }};
};

} // namespace

TEST_CASE_FIXTURE(Pace, "an app someone uses draws at the display's rate, and at half of 120 once nobody does") {
  handle(SDL_EVENT_MOUSE_MOTION);

  CHECK(pace.period(kRefresh120, Clock::now()) == kRefresh120);
  CHECK(pace.period(kRefresh120, Clock::now() + 1s) == kRefresh120);
  CHECK(atRest(kRefresh120) == 2 * kRefresh120);
}

TEST_CASE_FIXTURE(Pace, "at rest a frame stays as long as whole refreshes of the display, near a 60th of a second") {
  CHECK(atRest(16'683us) == 16'683us);
  CHECK(atRest(13'333us) == 13'333us);
  CHECK(atRest(6'944us) == 2 * 6'944us);
  CHECK(atRest(4'166us) == 4 * 4'166us);
}

TEST_CASE_FIXTURE(Pace, "a window out of sight draws once a second, until something is done with it") {
  outOfSight = true;

  CHECK(atRest(kRefresh120) == 1s);
  handle(SDL_EVENT_WINDOW_EXPOSED);
  CHECK(pace.period(kRefresh120, Clock::now()) == kRefresh120);
}

TEST_CASE_FIXTURE(Pace, "a film that plays has every frame of the display, out of sight too") {
  const auto film = std::make_shared<Film>();
  addMediaSession(film);
  outOfSight = true;

  CHECK(atRest(kRefresh120) == kRefresh120);
  film->pause();
  CHECK(atRest(kRefresh120) == 1s);
}

TEST_CASE("a stick that trembles is not someone who uses the app, one that is pushed is") {
  const testing::MainLoopScope mainLoop;
  FramePace pace([] { return false; });
  SDL_Event stick{};
  stick.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
  std::this_thread::sleep_for(20ms);
  const auto later = Clock::now() + 1'990ms;

  stick.gaxis.value = 900;
  pace.handleEvent(stick);
  CHECK(pace.period(kRefresh120, later) == 2 * kRefresh120);
  stick.gaxis.value = -20'000;
  pace.handleEvent(stick);
  CHECK(pace.period(kRefresh120, later) == kRefresh120);
}

} // namespace rnwebos
