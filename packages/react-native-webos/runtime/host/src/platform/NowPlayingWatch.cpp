#include "NowPlayingWatch.h"

#include "../logging/Log.h"
#include "../threading/MainThread.h"
#include "../threading/ThreadName.h"
#include "NowPlayingArtwork.h"

#include <format>
#include <utility>

namespace rnwebos {

namespace {

// A button moves the film the panel shows, never another one of the app.
template <typename Act>
void onShownSession(Act act) {
  const auto session = currentMediaSession();
  if (session != nullptr && session->nowPlaying()) act(*session);
}

void toggle(MediaSession &session) {
  if (session.isPlaying()) {
    session.pause();
  } else {
    session.play();
  }
}

NowPlayingPanel::Buttons buttonsOfSessions(const std::shared_ptr<MediaKeyOnce> &keys) {
  const auto button = [&keys](void (*act)(MediaSession &session)) {
    return [keys, act] {
      if (!keys->windowHad()) onShownSession(act);
    };
  };
  return {
      .play = button([](MediaSession &session) { session.play(); }),
      .pause = button([](MediaSession &session) { session.pause(); }),
      .toggle = button(toggle),
      .seekBy = [](double seconds) { onShownSession([seconds](MediaSession &session) { session.seekBy(seconds); }); },
      .seekTo = [](double seconds) { onShownSession([seconds](MediaSession &session) { session.seekTo(seconds); }); },
  };
}

} // namespace

NowPlayingPanel::~NowPlayingPanel() = default;

NowPlayingWatch::NowPlayingWatch(std::filesystem::path directory)
    : NowPlayingWatch(std::move(directory), NowPlayingPanel::ofThisComputer, rnwebos::fetchArtwork) {}

NowPlayingWatch::NowPlayingWatch(std::filesystem::path directory, MakePanel makePanel, Fetch fetch)
    : directory_(std::move(directory)),
      makePanel_(std::move(makePanel)),
      fetch_(std::move(fetch)),
      asked_(std::make_shared<std::atomic<bool>>(false)) {
  observeMediaSessions([this, asked = asked_] {
    if (asked->exchange(true)) return;
    runOnMainThread([this, watch = std::weak_ptr(asked)] {
      if (!watch.expired()) update();
    });
  });
}

NowPlayingWatch::~NowPlayingWatch() {
  observeMediaSessions(nullptr);
}

bool NowPlayingWatch::handleEvent(const SDL_Event &event) {
  return keys_->panelHad(event);
}

void NowPlayingWatch::update() {
  *asked_ = false;
  const auto session = currentMediaSession();
  if (const auto film = session != nullptr ? session->nowPlaying() : std::nullopt) {
    show(*film);
  } else if (std::exchange(shown_, false)) {
    panel_->clear();
  }
}

void NowPlayingWatch::show(const NowPlaying &film) {
  if (!std::exchange(panelMade_, true)) panel_ = makePanel_(buttonsOfSessions(keys_));
  if (panel_ == nullptr) return;
  shown_ = true;
  if (film.artwork != artworkUrl_) {
    artworkUrl_ = film.artwork;
    artwork_.clear();
    lookForArtwork();
  }
  panel_->show(film, artwork_);
}

void NowPlayingWatch::lookForArtwork() {
  if (fetching_) {
    fetcher_.request_stop();
    return;
  }
  if (artworkUrl_.empty()) return;
  fetching_ = true;
  // A panel keeps the picture of a file it knows: the next film's is in another one.
  const auto first = directory_ / "now-playing-1.png";
  lastFile_ = lastFile_ == first ? directory_ / "now-playing-2.png" : first;
  fetcher_ = std::jthread([this, file = lastFile_, url = artworkUrl_, fetch = fetch_, watch = std::weak_ptr(asked_)](const std::stop_token &stop) {
    nameThisThread("now-playing");
    std::filesystem::path fetched;
    try {
      fetch(url, file, stop);
      fetched = file;
    } catch (const std::exception &error) {
      if (!stop.stop_requested()) log(LogLevel::Debug, std::format("No picture of what plays: {}", error.what()));
    }
    runOnMainThread([this, url, fetched, watch] {
      if (!watch.expired()) artworkFetched(url, fetched);
    });
  });
}

void NowPlayingWatch::artworkFetched(const std::string &url, const std::filesystem::path &file) {
  fetching_ = false;
  if (url != artworkUrl_) {
    lookForArtwork();
    return;
  }
  artwork_ = file;
  if (shown_) update();
}

} // namespace rnwebos
