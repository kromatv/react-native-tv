#pragma once

#include "platform/PictureWindow.h"

#include <functional>
#include <memory>

namespace rnwebos::expo {

class VideoPlayer;

/// The film of a player in a small window above the others, for as long as
/// this lives. Main thread only.
class PictureInPicture final {
 public:
  /// Whether the app is in a window of its own, beside which there is room for another one.
  static bool isSupported();

  /// Throws HostWindowError when the window cannot open or the player's
  /// pictures cannot leave the view. `ended` runs when the window's owner
  /// closed it, with the film paused, or went back to the app.
  PictureInPicture(std::shared_ptr<VideoPlayer> player, std::function<void()> ended);
  ~PictureInPicture();

  PictureInPicture(const PictureInPicture &) = delete;
  PictureInPicture &operator=(const PictureInPicture &) = delete;

 private:
  PictureWindow::Owner owner();
  void toggle();
  void close();
  void expand();
  void endOncePaused();

  const std::shared_ptr<VideoPlayer> player_;
  const std::function<void()> ended_;
  PictureWindow window_;
  MainLoop::Id waiting_{0};
  /// Gone with this: a press waits for the window to be done with its event.
  const std::shared_ptr<PictureInPicture *> alive_{std::make_shared<PictureInPicture *>(this)};
};

} // namespace rnwebos::expo
