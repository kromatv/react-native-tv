#pragma once

#include "../tv/MediaSessions.h"

#include <filesystem>
#include <functional>
#include <memory>

namespace rnwebos {

/// Where a computer shows what plays, with buttons for it: the Now Playing
/// widget of a Mac, the media controls of Windows, and the player a Linux
/// desktop finds over MPRIS. The media keys of a keyboard or of headphones come
/// through it too, whichever window is in front. Main thread only.
class NowPlayingPanel {
 public:
  /// What its buttons do, called on the main thread.
  struct Buttons {
    std::function<void()> play;
    std::function<void()> pause;
    std::function<void()> toggle;
    std::function<void(double seconds)> seekBy;
    std::function<void(double seconds)> seekTo;
  };

  /// Null where the computer has no such place.
  static std::unique_ptr<NowPlayingPanel> ofThisComputer(Buttons buttons);

  NowPlayingPanel() = default;
  virtual ~NowPlayingPanel();
  NowPlayingPanel(const NowPlayingPanel &) = delete;
  NowPlayingPanel &operator=(const NowPlayingPanel &) = delete;

  /// Shows `film`, with the picture in `artwork`, or none when it is empty.
  virtual void show(const NowPlaying &film, const std::filesystem::path &artwork) = 0;
  virtual void clear() = 0;
};

} // namespace rnwebos
