#pragma once

#include "MpvPlayer.h"
#include "VideoTestSupport.test.h"

#include <unistd.h>

#include <cstdio>
#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace rnwebos::expo::testing {

/// A file in the temporary directory for as long as this lives.
class TemporaryFile final {
 public:
  TemporaryFile(std::string_view extension, std::string_view content)
      : path_(std::format("/tmp/rn-webos-mpv-player-XXXXXX{}", extension)) {
    const int descriptor = mkstemps(path_.data(), static_cast<int>(extension.size()));
    if (descriptor < 0) throw std::runtime_error("cannot create a file in the temporary directory");
    std::FILE *file = fdopen(descriptor, "wb");
    std::fwrite(content.data(), 1, content.size(), file);
    std::fclose(file);
  }
  ~TemporaryFile() {
    unlink(path_.c_str());
  }
  TemporaryFile(const TemporaryFile &) = delete;
  TemporaryFile &operator=(const TemporaryFile &) = delete;

  const char *path() const {
    return path_.c_str();
  }

 private:
  std::string path_;
};

/// Two seconds of green at 25 frames a second, uncompressed, as a Y4M file.
inline std::string greenFilm(std::size_t width, std::size_t height) {
  const auto chroma = width / 2 * (height / 2);
  const auto frame = "FRAME\n" + std::string(width * height, '\x96') + std::string(chroma, ',') + std::string(chroma, '\x15');
  auto film = std::format("YUV4MPEG2 W{} H{} F25:1 Ip A1:1 C420jpeg\n", width, height);
  for (int count = 0; count < 50; ++count) film += frame;
  return film;
}

struct MpvFixture {
  TemporaryFile green{".y4m", greenFilm(64, 36)};
  rnwebos::testing::MainLoopScope mainLoop;
  RecordingListener listener;
  std::unique_ptr<MpvPlayer> player{MpvPlayer::make(listener, 1)};

  bool load(const std::string &uri, const SourceHeaders &headers = {}) {
    player->load({.uri = uri, .headers = headers});
    return pumpUntil([this] { return !listener.lines.empty(); });
  }
};

} // namespace rnwebos::expo::testing
