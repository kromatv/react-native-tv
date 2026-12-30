#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace rnwebos {

/// What a now playing panel says of a film.
struct NowPlaying {
  std::string title;
  std::string artist;
  /// The address of its picture, or nothing.
  std::string artwork;
  double position{0};
  /// 0 while it is not known.
  double duration{0};
  double rate{1};
  bool playing{false};
};

/// A player the host can drive without JavaScript, as when the app leaves the
/// foreground. Every method may be called from any thread.
class MediaSession {
 public:
  virtual ~MediaSession();

  virtual bool isPlaying() const = 0;
  /// expo-video's `staysActiveInBackground`.
  virtual bool staysActiveInBackground() const = 0;
  /// What it plays, while the app wants that shown: expo-video's `showNowPlayingNotification`.
  virtual std::optional<NowPlaying> nowPlaying() const;
  virtual void play() = 0;
  virtual void pause() = 0;
  virtual void restart() = 0;
  virtual void seekBy(double seconds) = 0;
  virtual void seekTo(double seconds) = 0;
  /// Shows the first subtitle track, or none; false when the media has none to show.
  virtual bool setSubtitlesEnabled(bool enabled) = 0;
  /// The app left the foreground, or came back to it: a session tells its
  /// pipeline, which then may or may not give its decoder to another app.
  virtual void appForegroundChanged(bool foreground);
};

/// Makes `session` known to the TV until it is destroyed.
void addMediaSession(const std::shared_ptr<MediaSession> &session);

/// Marks `session` as the one the user last played.
void markMediaSessionActive(const MediaSession *session);

/// The session a command from outside the app is for: the one playing, else the one last
/// played, else the one created last.
std::shared_ptr<MediaSession> currentMediaSession();

/// Calls `observer`, from any thread, when the answer of a session's `nowPlaying` is another one
/// than time alone makes it. It takes the place of the observer before it; none stops the calls.
void observeMediaSessions(std::function<void()> observer);

/// Tells the observer that a session changed.
void mediaSessionChanged();

/// Pauses every playing session that may not stay active in the background, as
/// expo-video does on Android when the app is backgrounded, logs the ones
/// that keep playing (webOS keeps a hidden app running), and tells every
/// session the app is hidden.
void pauseMediaSessionsForBackground();

/// Tells every session the app is the one the user sees again. Nothing
/// resumes by itself.
void resumeMediaSessionsForForeground();

} // namespace rnwebos
