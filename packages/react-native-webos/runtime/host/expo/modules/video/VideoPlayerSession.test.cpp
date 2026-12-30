#include "VideoPlayerHarness.test.h"

#include <doctest/doctest.h>

namespace rnwebos::expo {

using testing::createVideoPlayer;
using testing::ExpoTestRuntime;

namespace {

std::shared_ptr<VideoPlayer> playerWith(ExpoTestRuntime &expo, const std::string &metadata) {
  auto native = createVideoPlayer(expo, std::string("{ uri: '") + testing::kNeverLoads + "', metadata: " + metadata + " }");
  for (int round = 0; round < 3; ++round) expo.pump();
  return native;
}

} // namespace

TEST_CASE("a film is shown as playing once its player asks for it, with what its source says of it") {
  ExpoTestRuntime expo;
  const auto native = playerWith(expo, "{ title: 'Nosferatu', artist: 'Murnau', artwork: 'https://example.com/a.png' }");

  CHECK_FALSE(native->nowPlaying());
  expo.eval("player.showNowPlayingNotification = true;");
  const auto film = native->nowPlaying();

  REQUIRE(film);
  CHECK(film->title == "Nosferatu");
  CHECK(film->artist == "Murnau");
  CHECK(film->artwork == "https://example.com/a.png");
  CHECK(film->rate == 1);
  CHECK_FALSE(film->playing);
}

TEST_CASE("a film with no title of its own is shown without one") {
  ExpoTestRuntime expo;
  const auto native = playerWith(expo, "{ title: 7 }");

  expo.eval("player.showNowPlayingNotification = true;");

  REQUIRE(native->nowPlaying());
  CHECK(native->nowPlaying()->title.empty());
}

TEST_CASE("a player stays active in the background only when it is asked to") {
  ExpoTestRuntime expo;
  const auto native = playerWith(expo, "{}");

  CHECK_FALSE(native->staysActiveInBackground());
  expo.eval("player.staysActiveInBackground = true;");

  CHECK(native->staysActiveInBackground());
}

TEST_CASE("the subtitles of a player with none cannot be turned on") {
  ExpoTestRuntime expo;
  const auto native = playerWith(expo, "{}");

  CHECK_FALSE(native->setSubtitlesEnabled(true));
}

} // namespace rnwebos::expo
