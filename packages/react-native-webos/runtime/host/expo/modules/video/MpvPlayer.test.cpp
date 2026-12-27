#include "MpvPlayer.h"

#include "VideoTestSupport.test.h"

#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"

#include <doctest/doctest.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

namespace rnwebos::expo {

using testing::pumpFor;
using testing::pumpUntil;
using testing::RecordingListener;

namespace {

/// Two seconds of green at 25 frames a second, uncompressed: a Y4M file in the
/// temporary directory for as long as this lives.
class GreenFilm {
 public:
  GreenFilm() {
    const int descriptor = mkstemps(path_.data(), 4);
    if (descriptor < 0) throw std::runtime_error("cannot create a film in the temporary directory");
    std::FILE *file = fdopen(descriptor, "wb");
    std::fputs("YUV4MPEG2 W64 H36 F25:1 Ip A1:1 C420jpeg\n", file);
    std::vector<unsigned char> frame(64 * 36, 150);
    frame.insert(frame.end(), 32 * 18, 44);
    frame.insert(frame.end(), 32 * 18, 21);
    for (int count = 0; count < 50; ++count) {
      std::fputs("FRAME\n", file);
      std::fwrite(frame.data(), 1, frame.size(), file);
    }
    std::fclose(file);
  }
  ~GreenFilm() {
    unlink(path_.c_str());
  }
  GreenFilm(const GreenFilm &) = delete;
  GreenFilm &operator=(const GreenFilm &) = delete;

  const char *path() const {
    return path_.c_str();
  }

 private:
  std::string path_ = "/tmp/rn-webos-mpv-player-XXXXXX.y4m";
};

struct Fixture {
  GreenFilm green;
  rnwebos::testing::MainLoopScope mainLoop;
  RecordingListener listener;
  std::unique_ptr<MpvPlayer> player{MpvPlayer::make(listener, 1)};

  bool load(const char *uri) {
    player->load({.uri = uri, .headers = {}});
    return pumpUntil([this] { return !listener.lines.empty(); });
  }
};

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
