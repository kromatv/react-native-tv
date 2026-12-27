#pragma once

#include "MpvLibrary.h"

#include "views/PixelGeometry.h"

#include "include/core/SkImage.h"
#include "include/core/SkRefCnt.h"

#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

namespace rnwebos::expo {

/// The pictures of one mpv player: a thread converts each frame when it is due,
/// since that takes milliseconds the main thread needs, and hands it over on
/// the main thread. A frame the main thread had no time to take is replaced by
/// the next one. Made, resized and destroyed on the main thread.
class MpvFrames final {
 public:
  using Handler = std::function<void(sk_sp<SkImage> picture)>;

  /// The frames of `player`, or null when libmpv refuses to draw them. It has
  /// to be destroyed before `player` is.
  static std::unique_ptr<MpvFrames> of(const mpv::Api &api, mpv::Handle *player, Handler handler);
  ~MpvFrames();

  MpvFrames(const MpvFrames &) = delete;
  MpvFrames &operator=(const MpvFrames &) = delete;

  /// The size of the pictures, and draws the current one again. Nothing is
  /// drawn at an empty size, which is the first one and forgets that picture.
  void setSize(PixelSize size);

 private:
  MpvFrames(const mpv::Api &api, mpv::RenderContext *context, Handler handler);

  struct Mailbox;

  struct Change {
    bool updated;
    bool resized;
  };

  void run();
  /// Waits for mpv or for `setSize`; nothing once this is being destroyed.
  std::optional<Change> nextChange();
  /// The size to draw at, empty when there is nothing new to draw.
  PixelSize sizeDue(bool isNew, bool isResized);
  sk_sp<SkImage> render(PixelSize size) const;

  const mpv::Api &api_;
  mpv::RenderContext *const context_;
  const std::shared_ptr<Mailbox> mailbox_;
  std::mutex mutex_;
  std::condition_variable changed_;
  PixelSize size_;
  bool updated_{false};
  bool resized_{false};
  bool hasFrame_{false};
  bool closing_{false};
  std::jthread thread_;
};

} // namespace rnwebos::expo
