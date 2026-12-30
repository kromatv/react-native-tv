#include "Mpris.h"

#include <doctest/doctest.h>

#include <algorithm>

namespace rnwebos {

namespace {

using namespace std::chrono_literals;

MprisFilm playing() {
  return {
      .film = {.title = "Sintel", .artist = "2010", .position = 60, .duration = 888, .rate = 1, .playing = true},
      .artwork = "/tmp/a picture",
      .number = 3,
      .at = MprisFilm::Clock::now(),
  };
}

DBusValue valueOf(const DBusDictionary &properties, const std::string &name) {
  const auto found = std::ranges::find(properties, name, &DBusEntry::name);
  REQUIRE(found != properties.end());
  return found->value;
}

} // namespace

TEST_CASE("a film on the bus says what it is, how long and where its picture is") {
  const auto metadata = std::get<DBusDictionary>(valueOf(mprisPlayer(playing()), "Metadata"));

  CHECK(metadata == DBusDictionary{
                        {"mpris:trackid", DBusPath{"/film/3"}},
                        {"xesam:title", std::string("Sintel")},
                        {"mpris:length", std::int64_t{888'000'000}},
                        {"xesam:artist", std::vector<std::string>{"2010"}},
                        {"mpris:artUrl", std::string("file:///tmp/a%20picture")},
                    });
}

TEST_CASE("a film whose length is not known yet cannot be moved in") {
  auto film = playing();
  film.film.duration = 0;

  CHECK(valueOf(mprisPlayer(playing()), "CanSeek") == DBusValue(true));
  CHECK(valueOf(mprisPlayer(film), "CanSeek") == DBusValue(false));
  CHECK_FALSE(film.holds(10));
}

TEST_CASE("a film moves on its own while it plays, at its own speed, and stays where it is while paused") {
  auto film = playing();
  film.film.rate = 2;
  auto paused = film;
  paused.film.playing = false;

  CHECK(film.positionAt(film.at + 5s) == doctest::Approx(70));
  CHECK(paused.positionAt(film.at + 5s) == doctest::Approx(60));
  CHECK(valueOf(mprisPlayer(film), "PlaybackStatus") == DBusValue(std::string("Playing")));
  CHECK(valueOf(mprisPlayer(paused), "PlaybackStatus") == DBusValue(std::string("Paused")));
}

TEST_CASE("only a place time does not bring a film to is a jump") {
  const auto film = playing();
  auto next = film;
  next.at = film.at + 5s;
  next.film.position = 65.2;
  auto moved = next;
  moved.film.position = 300;
  auto another = moved;
  another.number = 4;

  CHECK_FALSE(film.jumpedTo(next));
  CHECK(film.jumpedTo(moved));
  CHECK_FALSE(film.jumpedTo(another));
}

} // namespace rnwebos
