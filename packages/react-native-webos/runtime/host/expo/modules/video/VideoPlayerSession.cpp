#include "VideoPlayer.h"

namespace rnwebos::expo {

namespace {

std::string textIn(const folly::dynamic *object, const char *name) {
  const auto *field = object != nullptr && object->isObject() ? object->get_ptr(name) : nullptr;
  return field != nullptr && field->isString() ? field->getString() : std::string();
}

} // namespace

bool VideoPlayer::isPlaying() const {
  return playing();
}

bool VideoPlayer::staysActiveInBackground() const {
  const auto value = stored("staysActiveInBackground", false);
  return value.isBool() && value.getBool();
}

std::optional<NowPlaying> VideoPlayer::nowPlaying() const {
  std::lock_guard lock(mutex_);
  if (const auto *shown = snapshot_.stored.get_ptr("showNowPlayingNotification");
      shown == nullptr || !shown->isBool() || !shown->getBool()) {
    return std::nullopt;
  }
  if (snapshot_.status == PlayerStatus::Idle) return std::nullopt;
  const auto *metadata = snapshot_.source.isObject() ? snapshot_.source.get_ptr("metadata") : nullptr;
  return NowPlaying{
      .title = textIn(metadata, "title"),
      .artist = textIn(metadata, "artist"),
      .artwork = textIn(metadata, "artwork"),
      .position = positionLocked(),
      .duration = snapshot_.duration,
      .rate = snapshot_.rate,
      .playing = snapshot_.playing,
  };
}

void VideoPlayer::sharedObjectDidRelease() {
  store("showNowPlayingNotification", false);
  command([](MediaPlayer &media) { media.release(); });
}

void VideoPlayer::restart() {
  replay();
}

void VideoPlayer::seekTo(double seconds) {
  setCurrentTime(seconds);
}

bool VideoPlayer::setSubtitlesEnabled(bool enabled) {
  int index = -1;
  {
    std::lock_guard lock(mutex_);
    const auto &tracks = snapshot_.media.textTracks;
    if (tracks.empty()) return false;
    if (enabled) index = tracks.front().index;
  }
  command([index](MediaPlayer &media) { media.selectTrack(TrackKind::Text, index); });
  return true;
}

void VideoPlayer::appForegroundChanged(bool foreground) {
  command([foreground](MediaPlayer &media) { media.setForeground(foreground); });
}

} // namespace rnwebos::expo
