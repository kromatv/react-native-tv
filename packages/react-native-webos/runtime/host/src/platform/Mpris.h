#pragma once

#include "../tv/MediaSessions.h"
#include "DBusValue.h"

#include <chrono>
#include <filesystem>
#include <string>

namespace rnwebos {

/// The object a Linux desktop reads a player from, and the interfaces it has
/// (docs/reference/steam-deck.md, section 7).
constexpr const char *kMprisPath = "/org/mpris/MediaPlayer2";
constexpr const char *kMprisApp = "org.mpris.MediaPlayer2";
constexpr const char *kMprisPlayer = "org.mpris.MediaPlayer2.Player";
/// A second, in the microseconds it counts in.
constexpr double kMprisSecond = 1'000'000;

/// A film as the bus tells it.
struct MprisFilm {
  using Clock = std::chrono::steady_clock;

  NowPlaying film;
  std::filesystem::path artwork;
  /// Which film since the app started: its path on the bus is made from it.
  int number{0};
  /// When `film` said where it is.
  Clock::time_point at{};

  double positionAt(Clock::time_point now) const;
  /// Whether `next` is somewhere else in this film than time brought it.
  bool jumpedTo(const MprisFilm &next) const;
  bool holds(double seconds) const;
  DBusPath path() const;
};

/// The properties of `kMprisApp`: `desktopEntry` is the name of the app's `.desktop` file.
DBusDictionary mprisApp(const std::string &name, const std::string &desktopEntry);

/// The properties of `kMprisPlayer`, but for `Position`, whose changes are never announced.
DBusDictionary mprisPlayer(const MprisFilm &film);

std::int64_t mprisTime(double seconds);

} // namespace rnwebos
