#include "NowPlayingPanel.h"

#include "../threading/MainThread.h"

#include <AppKit/AppKit.h>
#include <MediaPlayer/MediaPlayer.h>

#include <utility>

namespace rnwebos {

namespace {

constexpr double kSkipSeconds = 10;

NSString *text(const std::string &value) {
  return [NSString stringWithUTF8String:value.c_str()];
}

MPMediaItemArtwork *artworkIn(const std::filesystem::path &file) {
  NSImage *picture = file.empty() ? nil : [[NSImage alloc] initWithContentsOfFile:text(file.string())];
  if (picture == nil) return nil;
  return [[MPMediaItemArtwork alloc] initWithBoundsSize:picture.size
                                         requestHandler:^NSImage *(CGSize) {
                                           return picture;
                                         }];
}

NSDictionary *describe(const NowPlaying &film, MPMediaItemArtwork *artwork) {
  NSMutableDictionary *info = [NSMutableDictionary dictionary];
  info[MPMediaItemPropertyTitle] = text(film.title);
  info[MPMediaItemPropertyArtist] = film.artist.empty() ? nil : text(film.artist);
  info[MPMediaItemPropertyArtwork] = artwork;
  info[MPMediaItemPropertyPlaybackDuration] = film.duration > 0 ? @(film.duration) : nil;
  info[MPNowPlayingInfoPropertyElapsedPlaybackTime] = @(film.position);
  info[MPNowPlayingInfoPropertyDefaultPlaybackRate] = @(film.rate);
  info[MPNowPlayingInfoPropertyPlaybackRate] = @(film.playing ? film.rate : 0);
  info[MPNowPlayingInfoPropertyMediaType] = @(MPNowPlayingInfoMediaTypeVideo);
  return info;
}

/// The Now Playing widget of Control Center and the menu bar.
class MacPanel final : public NowPlayingPanel {
 public:
  explicit MacPanel(Buttons buttons);
  ~MacPanel() override;
  MacPanel(const MacPanel &) = delete;
  MacPanel &operator=(const MacPanel &) = delete;

  void show(const NowPlaying &film, const std::filesystem::path &artwork) override;
  void clear() override;

 private:
  void on(MPRemoteCommand *command, void (^act)(MPRemoteCommandEvent *event));

  NSMutableArray<MPRemoteCommand *> *const commands_ = [NSMutableArray array];
  std::filesystem::path artworkFile_;
  MPMediaItemArtwork *artwork_{nil};
};

MacPanel::MacPanel(Buttons buttons) {
  MPRemoteCommandCenter *center = MPRemoteCommandCenter.sharedCommandCenter;
  const auto press = [](std::function<void()> act) {
    return ^(MPRemoteCommandEvent *) {
      runOnMainThread(act);
    };
  };
  const auto skip = [seekBy = buttons.seekBy](double direction) {
    return ^(MPRemoteCommandEvent *event) {
      const double seconds = direction * static_cast<MPSkipIntervalCommandEvent *>(event).interval;
      runOnMainThread([seekBy, seconds] { seekBy(seconds); });
    };
  };
  on(center.playCommand, press(buttons.play));
  on(center.pauseCommand, press(buttons.pause));
  on(center.stopCommand, press(buttons.pause));
  on(center.togglePlayPauseCommand, press(buttons.toggle));
  center.skipForwardCommand.preferredIntervals = @[ @(kSkipSeconds) ];
  center.skipBackwardCommand.preferredIntervals = @[ @(kSkipSeconds) ];
  on(center.skipForwardCommand, skip(1));
  on(center.skipBackwardCommand, skip(-1));
  on(center.changePlaybackPositionCommand, ^(MPRemoteCommandEvent *event) {
    const double seconds = static_cast<MPChangePlaybackPositionCommandEvent *>(event).positionTime;
    runOnMainThread([seekTo = buttons.seekTo, seconds] { seekTo(seconds); });
  });
}

MacPanel::~MacPanel() {
  for (MPRemoteCommand *command in commands_) [command removeTarget:nil];
  clear();
}

void MacPanel::on(MPRemoteCommand *command, void (^act)(MPRemoteCommandEvent *event)) {
  [command addTargetWithHandler:^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *event) {
    act(event);
    return MPRemoteCommandHandlerStatusSuccess;
  }];
  [commands_ addObject:command];
}

void MacPanel::show(const NowPlaying &film, const std::filesystem::path &artwork) {
  if (artwork != artworkFile_) {
    artworkFile_ = artwork;
    artwork_ = artworkIn(artwork);
  }
  MPNowPlayingInfoCenter *center = MPNowPlayingInfoCenter.defaultCenter;
  center.nowPlayingInfo = describe(film, artwork_);
  center.playbackState = film.playing ? MPNowPlayingPlaybackStatePlaying : MPNowPlayingPlaybackStatePaused;
}

void MacPanel::clear() {
  MPNowPlayingInfoCenter *center = MPNowPlayingInfoCenter.defaultCenter;
  center.nowPlayingInfo = nil;
  center.playbackState = MPNowPlayingPlaybackStateStopped;
}

} // namespace

std::unique_ptr<NowPlayingPanel> NowPlayingPanel::ofThisComputer(Buttons buttons) {
  return std::make_unique<MacPanel>(std::move(buttons));
}

} // namespace rnwebos
