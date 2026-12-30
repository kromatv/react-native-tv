#include "Mpris.h"

#include "../network/FileUri.h"

#include <cmath>
#include <format>

namespace rnwebos {

namespace {

constexpr double kJumpSeconds = 1;

DBusDictionary metadataOf(const MprisFilm &shown) {
  DBusDictionary metadata{{"mpris:trackid", shown.path()}, {"xesam:title", shown.film.title}};
  if (shown.film.duration > 0) metadata.emplace_back("mpris:length", mprisTime(shown.film.duration));
  if (!shown.film.artist.empty()) metadata.emplace_back("xesam:artist", std::vector{shown.film.artist});
  if (!shown.artwork.empty()) metadata.emplace_back("mpris:artUrl", fileUri(shown.artwork.string()));
  return metadata;
}

} // namespace

double MprisFilm::positionAt(Clock::time_point now) const {
  if (!film.playing) return film.position;
  return film.position + std::chrono::duration<double>(now - at).count() * film.rate;
}

bool MprisFilm::jumpedTo(const MprisFilm &next) const {
  return number == next.number && std::abs(positionAt(next.at) - next.film.position) > kJumpSeconds;
}

bool MprisFilm::holds(double seconds) const {
  return seconds >= 0 && seconds <= film.duration;
}

DBusPath MprisFilm::path() const {
  return {std::format("/film/{}", number)};
}

DBusDictionary mprisApp(const std::string &name, const std::string &desktopEntry) {
  return {
      {"CanQuit", false},
      {"CanRaise", false},
      {"HasTrackList", false},
      {"Identity", name},
      {"DesktopEntry", desktopEntry},
      {"SupportedUriSchemes", std::vector<std::string>()},
      {"SupportedMimeTypes", std::vector<std::string>()},
  };
}

DBusDictionary mprisPlayer(const MprisFilm &shown) {
  return {
      {"PlaybackStatus", std::string(shown.film.playing ? "Playing" : "Paused")},
      {"Rate", shown.film.rate},
      {"MinimumRate", shown.film.rate},
      {"MaximumRate", shown.film.rate},
      {"Volume", 1.0},
      {"Metadata", metadataOf(shown)},
      {"CanGoNext", false},
      {"CanGoPrevious", false},
      {"CanPlay", true},
      {"CanPause", true},
      {"CanSeek", shown.film.duration > 0},
      {"CanControl", true},
  };
}

std::int64_t mprisTime(double seconds) {
  return static_cast<std::int64_t>(std::llround(seconds * kMprisSecond));
}

} // namespace rnwebos
