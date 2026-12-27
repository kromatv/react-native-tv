#include "MpvPlayerHarness.test.h"

#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"

#include <doctest/doctest.h>

#include <cstdlib>
#include <string>

namespace rnwebos::expo {

using testing::pumpFor;
using testing::pumpUntil;

namespace {

using Fixture = testing::MpvFixture;

SkColor middleOf(Scene &scene) {
  SkBitmap window;
  window.allocN32Pixels(scene.size().width, scene.size().height);
  SkCanvas canvas(window);
  scene.setTransparent(true);
  scene.drawInto(canvas);
  return window.getColor(window.width() / 2, window.height() / 2);
}

bool isGreen(SkColor color) {
  return SkColorGetG(color) > 200 && SkColorGetR(color) < 60 && SkColorGetB(color) < 60;
}

} // namespace

TEST_SUITE("mpv player" * doctest::skip(mpv::api() == nullptr)) {
  TEST_CASE("a source loads with its length and the size of its picture") {
    Fixture fixture;
    REQUIRE(fixture.load(fixture.green.path()));
    CHECK(fixture.listener.lines.front() == "loaded 2.0 64x36 0+0");
  }

  TEST_CASE("the picture shows under what the app left transparent, before playback starts") {
    Fixture fixture;
    Scene scene(PixelSize{.width = 640, .height = 360});
    REQUIRE(fixture.load(fixture.green.path()));
    fixture.player->plane().show(scene, {}, {.x = 0, .y = 0, .width = 640, .height = 360});
    CHECK(pumpUntil([&] { return isGreen(middleOf(scene)); }));
    fixture.player->unload();
    CHECK(middleOf(scene) == SK_ColorBLACK);
  }

  TEST_CASE("a part of the picture fills the view") {
    Fixture fixture;
    Scene scene(PixelSize{.width = 640, .height = 360});
    REQUIRE(fixture.load(fixture.green.path()));
    auto &plane = fixture.player->plane();
    plane.show(scene, {.x = 16, .y = 9, .width = 32, .height = 18}, {.x = 0, .y = 0, .width = 640, .height = 360});
    CHECK(pumpUntil([&] { return isGreen(middleOf(scene)); }));
    plane.hide();
    CHECK(middleOf(scene) == SK_ColorTRANSPARENT);
    CHECK_FALSE(plane.windowId().empty());
  }

  TEST_CASE("playing moves the position, pausing stops it, and the end is reported once") {
    Fixture fixture;
    REQUIRE(fixture.load(fixture.green.path()));
    fixture.player->play();
    REQUIRE(pumpUntil([&] { return fixture.listener.position >= 0.3; }));
    CHECK(fixture.listener.has("playing"));
    fixture.player->pause();
    REQUIRE(pumpUntil([&] { return fixture.listener.has("paused"); }));
    const auto stopped = fixture.listener.positions;
    pumpFor(std::chrono::milliseconds(450));
    CHECK(fixture.listener.positions == stopped);
    fixture.player->play();
    REQUIRE(pumpUntil([&] { return fixture.listener.has("ended"); }));
    CHECK(fixture.listener.position == doctest::Approx(2).epsilon(0.05));
  }

  TEST_CASE("a seek buffers, then lands where it was asked") {
    Fixture fixture;
    REQUIRE(fixture.load(fixture.green.path()));
    pumpUntil([&] { return fixture.listener.has("buffered"); }, std::chrono::milliseconds(200));
    fixture.listener.lines.clear();
    fixture.player->seek(1);
    REQUIRE(pumpUntil([&] { return fixture.listener.has("seekDone") && fixture.listener.has("buffered"); }));
    CHECK(fixture.listener.lines.front() == "buffering");
    CHECK(fixture.listener.position == doctest::Approx(1).epsilon(0.05));
  }

  TEST_CASE("a seek to the end of a playing source ends it") {
    Fixture fixture;
    REQUIRE(fixture.load(fixture.green.path()));
    fixture.player->play();
    fixture.player->seek(99);
    CHECK(pumpUntil([&] { return fixture.listener.has("ended"); }));
  }

  TEST_CASE("a source that does not open fails, and the next one still plays") {
    Fixture fixture;
    REQUIRE(fixture.load("/nowhere/film.mkv"));
    CHECK(fixture.listener.lines.front().starts_with("failed: The TV cannot open the source"));
    fixture.listener.lines.clear();
    REQUIRE(fixture.load(fixture.green.path()));
    CHECK(fixture.listener.lines.front() == "loaded 2.0 64x36 0+0");
  }

  TEST_CASE("a codec the simulated TV has no decoder for fails as on a TV") {
    Fixture fixture;
    setenv("RN_WEBOS_SIMULATOR_REFUSED_CODECS", "truehd,rawvideo", 1);
    REQUIRE(fixture.load(fixture.green.path()));
    unsetenv("RN_WEBOS_SIMULATOR_REFUSED_CODECS");
    CHECK(fixture.listener.lines.front() == "failed: The TV cannot open the source: video codec not supported (201)");
    fixture.listener.lines.clear();
    REQUIRE(fixture.load(fixture.green.path()));
    CHECK(fixture.listener.lines.front() == "loaded 2.0 64x36 0+0");
  }
}

} // namespace rnwebos::expo
