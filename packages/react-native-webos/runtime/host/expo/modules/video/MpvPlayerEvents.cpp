#include "LunaMediaEvents.h"
#include "MpvCodecs.h"
#include "MpvPlayer.h"
#include "PlayerLog.h"

#include "platform/HostWindow.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string_view>

namespace rnwebos::expo {

namespace {

constexpr std::chrono::milliseconds kTick{200};
constexpr PixelSize kTvScreen{.width = 1920, .height = 1080};

PixelSize pictureSize(const VideoStream &video) {
  if (video.width <= 0 || video.height <= 0) return {};
  const auto *window = HostWindow::current();
  const auto screen = window != nullptr ? window->size() : kTvScreen;
  const auto scale = std::min(
      {1.0, static_cast<double>(screen.width) / video.width, static_cast<double>(screen.height) / video.height});
  return {
      .width = static_cast<int>(std::lround(video.width * scale)),
      .height = static_cast<int>(std::lround(video.height * scale))};
}

} // namespace

void MpvPlayer::drain() {
  while (true) {
    const auto *event = api_.waitEvent(player_, 0);
    if (event->id == mpv::EventId::None) return;
    handle(*event);
  }
}

void MpvPlayer::handle(const mpv::Event &event) {
  using enum mpv::EventId;
  switch (event.id) {
    case LogMessage: {
      const auto &line = *static_cast<const mpv::LogEvent *>(event.data);
      std::string_view text(line.text);
      while (text.ends_with('\n')) text.remove_suffix(1);
      playerLog(number_, std::format("mpv, {}: {}", line.prefix, text), LogLevel::Warning);
      return;
    }
    case SetPropertyReply:
    case CommandReply:
      return replied(event.reply, event.error);
    case FileLoaded:
      return fileLoaded();
    case EndFile:
      return fileEnded(*static_cast<const mpv::EndFileEvent *>(event.data));
    case VideoReconfig:
      return videoReconfigured();
    case Seek:
      if (seeking_) listener_.backendBuffering(true);
      return;
    case PlaybackRestart:
      return seekEnded();
    case PropertyChange:
      return changed(event.reply, *static_cast<const mpv::PropertyEvent *>(event.data));
    default:
      return;
  }
}

void MpvPlayer::replied(std::uint64_t reply, int error) {
  if (reply == Load + load_) {
    current_ = error >= 0;
    if (!current_) listener_.backendFailed(std::format("The TV cannot open the source: {}", api_.errorString(error)));
    return;
  }
  if (!loaded_) return;
  switch (reply) {
    case Playing:
      listener_.backendPlayingChanged(true);
      if (atEnd_ && playing_ && !seeking_) reachedEnd();
      return;
    case Paused:
      return listener_.backendPlayingChanged(false);
    case SeekAccepted:
      if (error < 0) seekEnded();
      return;
    case AudioTrack:
      return listener_.backendTrackChanged(TrackKind::Audio, file_.media.audioTrack);
    case TextTrack:
      return listener_.backendTrackChanged(TrackKind::Text, file_.media.textTrack);
    default:
      return;
  }
}

void MpvPlayer::changed(std::uint64_t topic, const mpv::PropertyEvent &property) {
  if (!loaded_) return;
  if (property.format == mpv::Format::Double) changed(topic, *static_cast<const double *>(property.data));
  if (property.format == mpv::Format::Flag) changed(topic, *static_cast<const int *>(property.data) != 0);
}

void MpvPlayer::changed(std::uint64_t topic, double value) {
  if (topic == Position && !seeking_) position_ = value;
  if (topic == Buffered) buffered_ = value;
  if (topic == Duration && std::exchange(file_.media.duration, value) <= 0) listener_.backendLoaded(file_.media);
}

void MpvPlayer::changed(std::uint64_t topic, bool value) {
  if (topic == Buffering && !seeking_) listener_.backendBuffering(value);
  if (topic != AtEnd) return;
  atEnd_ = value;
  if (atEnd_ && playing_ && !seeking_) reachedEnd();
}

void MpvPlayer::fileLoaded() {
  if (!current_ || refused()) return;
  loaded_ = true;
  file_ = mpvMediaOf(api_, player_);
  playerLog(number_, std::format("mpv opened the source, {} s", decimal(file_.media.duration, 1)));
  drawPictures();
  listener_.backendLoaded(file_.media);
  buffered_ = mpvNumber(api_, player_, "demuxer-cache-time");
  reportPosition();
}

bool MpvPlayer::refused() {
  const int error = refusedCodecError(api_, player_);
  if (error == 0) return false;
  unload();
  listener_.backendFailed("The TV cannot open the source: " + describeMediaError(error, {}));
  return true;
}

void MpvPlayer::fileEnded(const mpv::EndFileEvent &end) {
  if (!current_ || end.reason != mpv::kEndFileError) return;
  const auto *problem = loaded_ ? "The TV's player failed" : "The TV cannot open the source";
  current_ = false;
  loaded_ = false;
  playing_ = false;
  clock_.cancel();
  listener_.backendFailed(std::format("{}: {}", problem, api_.errorString(end.error)));
}

void MpvPlayer::videoReconfigured() {
  if (!loaded_ || refused()) return;
  const auto width = static_cast<int>(mpvNumber(api_, player_, "dwidth"));
  const auto height = static_cast<int>(mpvNumber(api_, player_, "dheight"));
  auto &video = file_.media.video;
  if (width <= 0 || height <= 0 || (width == video.width && height == video.height)) return;
  video.width = width;
  video.height = height;
  drawPictures();
  listener_.backendVideoChanged(video);
}

void MpvPlayer::drawPictures() {
  frames_->setSize(pictureSize(file_.media.video));
}

void MpvPlayer::seekEnded() {
  if (!std::exchange(seeking_, false)) return;
  position_ = mpvNumber(api_, player_, "time-pos");
  listener_.backendSeekDone();
  listener_.backendPosition(position_);
  listener_.backendBuffering(false);
  if (!playing_) return;
  startClock();
  if (atEnd_) reachedEnd();
}

void MpvPlayer::reachedEnd() {
  playing_ = false;
  clock_.cancel();
  set(Nothing, "pause", true);
  position_ = file_.media.duration;
  listener_.backendPosition(position_);
  listener_.backendEnded();
}

void MpvPlayer::startClock() {
  clock_.start(kTick, [this] {
    reportPosition();
    startClock();
  });
}

void MpvPlayer::reportPosition() {
  listener_.backendPosition(position_);
  listener_.backendBuffered(std::clamp(buffered_, position_, std::max(position_, file_.media.duration)));
}

} // namespace rnwebos::expo
