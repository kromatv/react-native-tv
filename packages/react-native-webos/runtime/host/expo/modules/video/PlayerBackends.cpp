#include "PlayerBackends.h"

#include "AcbPlane.h"
#include "ExportedWindowPlane.h"
#include "LunaMediaPlayer.h"
#include "MpvPlayer.h"
#include "PipelineQuestions.h"
#include "PlayerLog.h"
#include "SimulatedPlayer.h"

#include "platform/LunaBus.h"
#include "platform/LunaClient.h"

#include <unistd.h>

#include <cstdlib>
#include <format>
#include <string_view>

namespace rnwebos::expo {

namespace {

std::string appId() {
  const char *id = std::getenv("APPID");
  return id != nullptr ? id : "";
}

// The connection is never closed: the pipeline unloads a media when the client
// that loaded it leaves the bus.
LunaConnection *connect() {
  using enum LogLevel;
  for (const auto &name : pipeline::busNames(appId(), getpid())) {
    std::string refusal;
    if (auto client = LunaClient::registerAs(name, &refusal)) {
      log(Info, "[video] on the Luna bus as " + name);
      return client.release();
    }
    if (refusal.empty()) return nullptr;
    log(Debug, std::format("[video] open question: the Luna bus refused the name {}: {}", name, refusal));
  }
  auto &own = LunaBus::get();
  if (!own.isAvailable()) return nullptr;
  log(Debug, "[video] open question: calling com.webos.media as the app itself, which the TV may deny");
  return &own;
}

LunaConnection *mediaConnection() {
  static LunaConnection *const connection = connect();
  return connection;
}

// webOS 4 has no exported window and still has the control block; webOS 5 deleted the block.
std::unique_ptr<VideoPlane> makePlane(int number) {
  if (const auto *api = acbApi()) {
    static AcbSession session(*api, appId());
    return std::make_unique<AcbPlane>(session, number);
  }
  return std::make_unique<ExportedWindowPlane>(number);
}

#if RN_WEBOS_SIMULATOR
bool wantsPictures() {
#if RN_WEBOS_COMPUTER
  return true;
#else
  const char *video = std::getenv("RN_WEBOS_SIMULATOR_VIDEO");
  return video != nullptr && std::string_view(video) == "mpv";
#endif
}

std::unique_ptr<PlayerBackend> decodingPlayer(PlayerBackendListener &listener, int number) {
  if (!wantsPictures()) return nullptr;
  if (auto player = MpvPlayer::make(listener, number)) return player;
  playerLog(number, "libmpv does not load, so the video is a test picture: install libmpv 2", LogLevel::Warning);
  return nullptr;
}
#endif

} // namespace

std::unique_ptr<PlayerBackend> makePlayerBackend(PlayerBackendListener &listener, int number) {
  if (auto *bus = mediaConnection()) {
    return std::make_unique<LunaMediaPlayer>(*bus, makePlane(number), listener, appId(), number);
  }
#if RN_WEBOS_SIMULATOR
  if (auto player = decodingPlayer(listener, number)) return player;
#endif
  return std::make_unique<SimulatedPlayer>(listener, number);
}

} // namespace rnwebos::expo
