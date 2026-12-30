#pragma once

#include "MediaKeyOnce.h"
#include "NowPlayingPanel.h"

#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <stop_token>
#include <string>
#include <string_view>
#include <thread>

namespace rnwebos {

/// Keeps the computer's now playing panel at what the app's players say, and
/// gives them what its buttons ask for. Main thread only.
class NowPlayingWatch final {
 public:
  using MakePanel = std::function<std::unique_ptr<NowPlayingPanel>(NowPlayingPanel::Buttons)>;
  /// Writes what `url` answers into `file`; throws when it cannot.
  using Fetch =
      std::function<void(const std::string &url, const std::filesystem::path &file, const std::stop_token &stop)>;

  /// `directory` keeps the picture of the film shown.
  explicit NowPlayingWatch(std::filesystem::path directory);
  NowPlayingWatch(std::filesystem::path directory, MakePanel makePanel, Fetch fetch);
  ~NowPlayingWatch();

  NowPlayingWatch(const NowPlayingWatch &) = delete;
  NowPlayingWatch &operator=(const NowPlayingWatch &) = delete;

  /// True when `event` is a media key the panel's button has already done.
  bool handleEvent(const SDL_Event &event);

 private:
  void update();
  void show(const NowPlaying &film);
  void lookForArtwork();
  void artworkFetched(std::string_view url, const std::filesystem::path &file);

  const std::filesystem::path directory_;
  const MakePanel makePanel_;
  const Fetch fetch_;
  /// Whether an update waits on the main thread, which finds this watch gone when this is.
  const std::shared_ptr<std::atomic<bool>> asked_;
  const std::shared_ptr<MediaKeyOnce> keys_ = std::make_shared<MediaKeyOnce>();
  std::unique_ptr<NowPlayingPanel> panel_;
  bool panelMade_{false};
  bool shown_{false};
  std::string artworkUrl_;
  std::filesystem::path artwork_;
  /// The picture before, which a panel may still read.
  std::filesystem::path lastFile_;
  bool fetching_{false};
  std::jthread fetcher_;
};

} // namespace rnwebos
