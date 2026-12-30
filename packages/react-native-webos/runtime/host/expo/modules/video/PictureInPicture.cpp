#include "PictureInPicture.h"

#include "MediaPlayer.h"
#include "VideoPlayer.h"

#include "platform/HostWindow.h"
#include "threading/MainThread.h"

#include <SDL3/SDL_video.h>

#include <chrono>
#include <utility>

namespace rnwebos::expo {

namespace {

constexpr PixelSize kUnknownPicture{.width = 16, .height = 9};
constexpr std::chrono::milliseconds kPausePeriod{20};

PixelSize shapeOf(const VideoPlayer &player) {
  const auto size = player.mediaPlayer()->pictureSize();
  return size.width > 0 && size.height > 0 ? size : kUnknownPicture;
}

} // namespace

bool PictureInPicture::isSupported() {
  const auto *app = HostWindow::current();
  return app != nullptr && app->isOnDesktop();
}

PictureInPicture::PictureInPicture(std::shared_ptr<VideoPlayer> player, std::function<void()> ended)
    : player_(std::move(player)), ended_(std::move(ended)), window_(shapeOf(*player_), owner()) {
  const bool leaves =
      player_->mediaPlayer()->sendPictures([this](sk_sp<SkImage> picture) { window_.show(std::move(picture)); });
  if (!leaves) throw HostWindowError("The pictures of this video cannot leave its view");
}

PictureInPicture::~PictureInPicture() {
  MainLoop::get().removeTimer(waiting_);
  player_->mediaPlayer()->sendPictures(nullptr);
}

PictureWindow::Owner PictureInPicture::owner() {
  const auto later = [this](void (PictureInPicture::*act)()) {
    return [this, act] {
      runOnMainThread([act, open = std::weak_ptr(alive_)] {
        if (const auto alive = open.lock()) ((*alive)->*act)();
      });
    };
  };
  return {
      .film =
          [this] {
            const double duration = player_->duration();
            return PictureFilm{.playing = player_->playing(), .progress = duration > 0 ? player_->currentTime() / duration : 0};
          },
      .toggle = later(&PictureInPicture::toggle),
      .close = later(&PictureInPicture::close),
      .expand = later(&PictureInPicture::expand),
  };
}

void PictureInPicture::toggle() {
  if (player_->playing()) {
    player_->pause();
  } else {
    player_->play();
  }
}

void PictureInPicture::expand() {
  SDL_RaiseWindow(HostWindow::current()->sdlWindow());
  ended_();
}

void PictureInPicture::close() {
  window_.hide();
  player_->pause();
  endOncePaused();
}

// What the app does next depends on whether the film still plays, as on iOS.
void PictureInPicture::endOncePaused() {
  if (!player_->playing()) return ended_();
  waiting_ = MainLoop::get().addTimer(kPausePeriod, [this] { endOncePaused(); });
}

} // namespace rnwebos::expo
