#include "MpvMedia.h"

#include <fast_float/fast_float.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <string_view>

namespace rnwebos::expo {

namespace {

constexpr int kMaxTracks = 256;

double numberIn(std::string_view text) {
  double value = 0;
  fast_float::from_chars(text.data(), text.data() + text.size(), value);
  return value;
}

int wholeIn(std::string_view text) {
  return static_cast<int>(std::lround(numberIn(text)));
}

class TrackReader {
 public:
  TrackReader(const mpv::Api &api, mpv::Handle *player, int index) : api_(api), player_(player), index_(index) {}

  std::string text(std::string_view field) const {
    return mpvProperty(api_, player_, std::format("track-list/{}/{}", index_, field));
  }
  bool is(std::string_view field) const {
    return text(field) == "yes";
  }

 private:
  const mpv::Api &api_;
  mpv::Handle *const player_;
  const int index_;
};

void addTrack(const TrackReader &track, std::vector<MediaTrack> &tracks, std::vector<std::string> &ids, int &selected) {
  const auto language = track.text("lang");
  const auto index = static_cast<int>(tracks.size());
  tracks.push_back({.index = index, .language = language.empty() ? "und" : language, .isDefault = track.is("default")});
  ids.push_back(track.text("id"));
  if (track.is("selected")) selected = index;
}

VideoStream videoOf(const TrackReader &track) {
  return {
      .width = wholeIn(track.text("demux-w")),
      .height = wholeIn(track.text("demux-h")),
      .fps = wholeIn(track.text("demux-fps")),
      .bitrate = wholeIn(track.text("demux-bitrate")),
      .codec = track.text("codec")};
}

} // namespace

std::string mpvProperty(const mpv::Api &api, mpv::Handle *player, const std::string &name) {
  char *value = api.getPropertyString(player, name.c_str());
  if (value == nullptr) return {};
  std::string text(value);
  api.free(value);
  return text;
}

double mpvNumber(const mpv::Api &api, mpv::Handle *player, const std::string &name) {
  return numberIn(mpvProperty(api, player, name));
}

MpvMedia mpvMediaOf(const mpv::Api &api, mpv::Handle *player) {
  MpvMedia found;
  found.media.duration = mpvNumber(api, player, "duration");
  const int count = std::min(kMaxTracks, static_cast<int>(mpvNumber(api, player, "track-list/count")));
  for (int index = 0; index < count; ++index) {
    const TrackReader track(api, player, index);
    const auto type = track.text("type");
    if (type == "audio") {
      addTrack(track, found.media.audioTracks, found.audioIds, found.media.audioTrack);
    } else if (type == "sub") {
      addTrack(track, found.media.textTracks, found.textIds, found.media.textTrack);
    } else if (type == "video" && track.is("selected")) {
      found.media.video = videoOf(track);
    }
  }
  if (found.media.audioTrack >= 0) markDefault(found.media.audioTracks, found.media.audioTrack);
  return found;
}

} // namespace rnwebos::expo
