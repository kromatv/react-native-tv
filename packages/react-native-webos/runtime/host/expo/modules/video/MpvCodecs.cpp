#include "MpvCodecs.h"

#include "MpvMedia.h"

#include <algorithm>
#include <cstdlib>
#include <ranges>
#include <string_view>

namespace rnwebos::expo {

namespace {

constexpr int kAudioCodecNotSupported = 200;
constexpr int kVideoCodecNotSupported = 201;

bool isRefused(std::string_view codec) {
  const char *refused = std::getenv("RN_WEBOS_SIMULATOR_REFUSED_CODECS");
  if (refused == nullptr || codec.empty()) return false;
  return std::ranges::any_of(std::string_view(refused) | std::views::split(','), [codec](auto entry) {
    return std::ranges::equal(entry, codec);
  });
}

bool isDeepH264([[maybe_unused]] std::string_view codec, [[maybe_unused]] std::string_view pixels) {
#if RN_WEBOS_COMPUTER
  return false;
#else
  return codec == "h264" && pixels.find("p10") != std::string_view::npos;
#endif
}

} // namespace

int refusedCodecError(const mpv::Api &api, mpv::Handle *player) {
  if (const auto video = mpvProperty(api, player, "current-tracks/video/codec");
      isRefused(video) || isDeepH264(video, mpvProperty(api, player, "video-params/pixelformat"))) {
    return kVideoCodecNotSupported;
  }
  return isRefused(mpvProperty(api, player, "current-tracks/audio/codec")) ? kAudioCodecNotSupported : 0;
}

} // namespace rnwebos::expo
