#include "../HttpTestServer.test.h"
#include "MpvPlayerHarness.test.h"
#include "PlayerBackends.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <format>
#include <string>
#include <string_view>

namespace rnwebos::expo {

using testing::greenFilm;
using testing::HttpTestServer;
using testing::pumpUntil;
using testing::TemporaryFile;

namespace {

using Fixture = testing::MpvFixture;

/// Two seconds of silence, 8,000 samples of 16 bits a second.
std::string silence() {
  constexpr std::string_view kHeader(
      "RIFF\x24\x7d\0\0WAVEfmt \x10\0\0\0\x01\0\x01\0\x40\x1f\0\0\x80\x3e\0\0\x02\0\x10\0data\0\x7d\0\0", 44);
  return std::string(kHeader) + std::string(32'000, '\0');
}

/// mpv's own way to play several files as the tracks of one.
std::string together(const TemporaryFile &film, const TemporaryFile &sound, const TemporaryFile &subtitles) {
  return std::format(
      "edl://{};!new_stream;!track_meta,lang=fr;{};!new_stream;{};!new_stream;!track_meta,lang=en;{}",
      film.path(),
      sound.path(),
      sound.path(),
      subtitles.path());
}

/// What a server answers while it still converts a film, to play from its first second.
std::string playlistStillWritten(int segments) {
  std::string playlist = "#EXTM3U\n#EXT-X-VERSION:3\n#EXT-X-TARGETDURATION:6\n#EXT-X-PLAYLIST-TYPE:EVENT\n#EXT-X-START:TIME-OFFSET=0\n";
  for (int segment = 0; segment < segments; ++segment) playlist += std::format("#EXTINF:6.0,\nsegment{}.ts\n", segment);
  return playlist;
}

} // namespace

TEST_SUITE("mpv player's sources" * doctest::skip(mpv::api() == nullptr)) {
  TEST_CASE("a film's audio and subtitle tracks are listed, and selected by index") {
    Fixture fixture;
    const TemporaryFile sound(".wav", silence());
    const TemporaryFile subtitles(".srt", "1\n00:00:00,000 --> 00:00:02,000\nHello\n");
    REQUIRE(fixture.load(together(fixture.green, sound, subtitles)));
    REQUIRE(fixture.listener.lines.front() == "loaded 2.0 64x36 2+1");
    const auto &loaded = fixture.listener.loaded;
    CHECK(loaded.audioTracks[0].language == "fr");
    CHECK(loaded.audioTracks[1].language == "und");
    CHECK(loaded.textTracks[0].language == "en");
    CHECK(loaded.audioTrack == 0);
    CHECK(loaded.textTrack == -1);

    fixture.player->selectTrack(TrackKind::Audio, 1);
    CHECK(pumpUntil([&] { return fixture.listener.has("audio track 1"); }));
    fixture.player->selectTrack(TrackKind::Text, 0);
    CHECK(pumpUntil([&] { return fixture.listener.has("text track 0"); }));
    fixture.player->selectTrack(TrackKind::Text, -1);
    fixture.player->selectTrack(TrackKind::Text, 7);
    fixture.player->play();
    CHECK(pumpUntil([&] { return fixture.listener.has("ended"); }));
  }

  TEST_CASE("a film plays at the rate it is asked") {
    Fixture fixture;
    REQUIRE(fixture.load(fixture.green.path()));
    fixture.player->setVolume(0.5);
    fixture.player->setRate(4);
    fixture.player->setForeground(true);
    const auto began = std::chrono::steady_clock::now();
    fixture.player->play();
    REQUIRE(pumpUntil([&] { return fixture.listener.has("ended"); }));
    CHECK(std::chrono::steady_clock::now() - began < std::chrono::milliseconds(1800));
  }

  TEST_CASE("a picture that changes size is reported") {
    Fixture fixture;
    const TemporaryFile smaller(".y4m", greenFilm(32, 18));
    REQUIRE(fixture.load(std::format("edl://{};{}", fixture.green.path(), smaller.path())));
    fixture.player->setRate(4);
    fixture.player->play();
    CHECK(pumpUntil([&] { return fixture.listener.has("video 32x18"); }));
  }

  TEST_CASE("only the headers a TV's player takes reach the server") {
    Fixture fixture;
    const HttpTestServer server(
        [](const std::string &) { return testing::httpResponse(200, "OK", greenFilm(64, 36), "Content-Type: video/x-yuv4mpeg\r\n"); });
    REQUIRE(fixture.load(server.url("/film.y4m"), {{"Referer", "https://film.example/"}, {"X-Token", "secret"}}));
    const auto requests = server.requests();
    REQUIRE_FALSE(requests.empty());
    CHECK(requests.front().find("https://film.example/") != std::string::npos);
    CHECK(requests.front().find("secret") == std::string::npos);
  }

  TEST_CASE("a playlist that is still written starts where it asks to") {
    Fixture fixture;
    const HttpTestServer server([](const std::string &request) {
      if (request.starts_with("GET /film.m3u8")) return testing::httpResponse(200, "OK", playlistStillWritten(20));
      return testing::httpResponse(404, "Not Found", "");
    });
    const auto segmentAsked = [&server] {
      const auto requests = server.requests();
      const auto asked = std::ranges::find_if(requests, [](const auto &request) { return request.starts_with("GET /segment"); });
      return asked == requests.end() ? std::string() : *asked;
    };
    fixture.player->load({.uri = server.url("/film.m3u8"), .headers = {}});
    REQUIRE(pumpUntil([&] { return !segmentAsked().empty(); }));
    CHECK(segmentAsked().starts_with("GET /segment0.ts "));
  }

  TEST_CASE("a film on https goes through the computer's proxy") {
    Fixture fixture;
    const HttpTestServer proxy([](const std::string &) { return testing::httpResponse(403, "Forbidden", ""); });
    const char *own = std::getenv("https_proxy");
    const std::string before = own != nullptr ? own : "";
    setenv("https_proxy", proxy.url("").c_str(), 1);
    REQUIRE(fixture.load("https://film.example/film.mkv"));
    if (before.empty()) {
      unsetenv("https_proxy");
    } else {
      setenv("https_proxy", before.c_str(), 1);
    }
    CHECK(fixture.listener.lines.front().starts_with("failed: "));
    REQUIRE_FALSE(proxy.requests().empty());
    CHECK(proxy.requests().front().starts_with("CONNECT film.example:443"));
  }

  TEST_CASE("the simulator plays the film itself where it is asked for") {
    rnwebos::testing::MainLoopScope mainLoop;
    const TemporaryFile film(".y4m", greenFilm(64, 36));
    testing::RecordingListener listener;
    setenv("RN_WEBOS_SIMULATOR_VIDEO", "mpv", 1);
    const auto player = makePlayerBackend(listener, 1);
    unsetenv("RN_WEBOS_SIMULATOR_VIDEO");
    player->load({.uri = film.path(), .headers = {}});
    REQUIRE(pumpUntil([&] { return !listener.lines.empty(); }));
    CHECK(listener.lines.front() == "loaded 2.0 64x36 0+0");
  }
}

} // namespace rnwebos::expo
