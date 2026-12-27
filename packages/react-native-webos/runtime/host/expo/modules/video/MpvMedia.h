#pragma once

#include "MpvLibrary.h"
#include "PlayerModel.h"

#include <string>
#include <vector>

namespace rnwebos::expo {

/// What a file mpv opened holds, and the ids mpv gives its tracks, by the
/// index they have in `media`.
struct MpvMedia {
  LoadedMedia media;
  std::vector<std::string> audioIds;
  std::vector<std::string> textIds;
};

/// The property `name` of `player` as mpv prints it, empty when it has none.
std::string mpvProperty(const mpv::Api &api, mpv::Handle *player, const std::string &name);

/// The property `name` of `player` as a number, 0 when it has none.
double mpvNumber(const mpv::Api &api, mpv::Handle *player, const std::string &name);

/// Reads the file `player` just opened.
MpvMedia mpvMediaOf(const mpv::Api &api, mpv::Handle *player);

} // namespace rnwebos::expo
