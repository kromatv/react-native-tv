#pragma once

#include "MpvLibrary.h"

namespace rnwebos::expo {

/// The error a TV without a decoder for the picture or the sound `player`
/// chose reports, 201 or 200, or 0 when it has both: the codecs it has none
/// for are in `RN_WEBOS_SIMULATOR_REFUSED_CODECS`, by FFmpeg's names, such as
/// `truehd,av1`. A 10-bit H.264 picture is one too, known once it is decoded.
int refusedCodecError(const mpv::Api &api, mpv::Handle *player);

} // namespace rnwebos::expo
