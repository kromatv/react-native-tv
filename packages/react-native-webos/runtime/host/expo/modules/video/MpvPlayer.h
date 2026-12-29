#pragma once

#include "MpvMedia.h"
#include "MpvPictures.h"
#include "MpvPlane.h"
#include "PlayerBackend.h"
#include "PlayerTimer.h"

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <string>

namespace rnwebos::expo {

/// The simulator's pipeline: libmpv opens the source, decodes it and paces it,
/// and the plane shows its frames. It reports what the TV's pipeline reports
/// at about its pace, and takes the three HTTP headers the TV takes. What it
/// can decode is FFmpeg's, which is more than a TV's. Main thread only.
class MpvPlayer final : public PlayerBackend {
 public:
  /// A player, or null where libmpv is not installed or does not start.
  static std::unique_ptr<MpvPlayer> make(PlayerBackendListener &listener, int number);
  ~MpvPlayer() override;

  MpvPlayer(const MpvPlayer &) = delete;
  MpvPlayer &operator=(const MpvPlayer &) = delete;

  void load(const MediaSource &source) override;
  void unload() override;
  void play() override;
  void pause() override;
  void seek(double seconds) override;
  void setRate(double rate) override;
  void setVolume(double volume) override;
  void selectTrack(TrackKind kind, int index) override;
  void setForeground(bool foreground) override;
  VideoPlane &plane() override;

 private:
  struct Wakeup;

  /// What a reply or a property change is about; a load adds its number to `Load`.
  enum Topic : std::uint64_t {
    Nothing,
    Playing,
    Paused,
    SeekAccepted,
    AudioTrack,
    TextTrack,
    Position,
    Duration,
    Buffered,
    Buffering,
    AtEnd,
    Load = 1000,
  };
  struct Observed;

  MpvPlayer(const mpv::Api &api, mpv::Handle *player, PlayerBackendListener &listener, int number);

  std::unique_ptr<MpvPictures> makePictures();
  void command(std::uint64_t reply, std::initializer_list<const char *> words);
  void set(std::uint64_t reply, const char *name, bool value);
  void set(std::uint64_t reply, const char *name, double value);
  void sendHeaders(const SourceHeaders &headers);

  void drain();
  void handle(const mpv::Event &event);
  void replied(std::uint64_t reply, int error);
  void changed(std::uint64_t topic, const mpv::PropertyEvent &property);
  void changed(std::uint64_t topic, double value);
  void changed(std::uint64_t topic, bool value);
  void fileLoaded();
  /// Fails and unloads a source the simulated TV has no decoder for.
  bool refused();
  void fileEnded(const mpv::EndFileEvent &end);
  void videoReconfigured();
  void drawPictures();
  void seekEnded();
  void reachedEnd();
  void startClock();
  void reportPosition();

  const mpv::Api &api_;
  mpv::Handle *const player_;
  PlayerBackendListener &listener_;
  const int number_;
  std::shared_ptr<Wakeup> wakeup_;
  MpvPlane plane_;
  std::unique_ptr<MpvPictures> frames_;
  PlayerTimer clock_;
  MpvMedia file_;
  /// Counts the loads, so that what mpv still says of the source before is told apart.
  std::uint64_t load_{0};
  bool current_{false};
  bool loaded_{false};
  bool playing_{false};
  bool seeking_{false};
  bool atEnd_{false};
  double position_{0};
  double buffered_{0};
};

} // namespace rnwebos::expo
