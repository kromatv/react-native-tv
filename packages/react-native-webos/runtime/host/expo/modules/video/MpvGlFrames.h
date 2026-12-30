#pragma once

#include "MpvLibrary.h"
#include "MpvPictures.h"

#include "include/core/SkImage.h"
#include "include/core/SkRefCnt.h"

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>

namespace rnwebos::expo {

class GlTextures;
class GlWorker;

/// The pictures of one mpv player drawn by the GPU: a GlWorker draws each frame
/// into a texture, straight from the hardware decoder's memory where there is
/// one, and hands the texture over on the main thread. No picture ever goes
/// through the processor's memory. Made, resized and destroyed on the main
/// thread.
class MpvGlFrames final : public MpvPictures {
 public:
  using Handler = std::function<void(sk_sp<SkImage> picture)>;

  /// The frames of `player`, or null when the window's OpenGL cannot be shared
  /// or libmpv refuses to draw with it. It has to be destroyed before `player` is.
  static std::unique_ptr<MpvGlFrames> of(const mpv::Api &api, mpv::Handle *player, Handler handler);
  ~MpvGlFrames() override;

  MpvGlFrames(const MpvGlFrames &) = delete;
  MpvGlFrames &operator=(const MpvGlFrames &) = delete;

  void setSize(PixelSize size) override;

 private:
  struct Mailbox;

  MpvGlFrames(const mpv::Api &api, std::unique_ptr<GlWorker> worker, Handler handler);

  bool open(mpv::Handle *player);
  void close();
  /// Draws the frame mpv has ready, once for all the calls made before it does. From any thread.
  void drawSoon();
  void drawDue();
  /// The size to draw at, empty when there is nothing new to draw.
  PixelSize sizeDue(bool isNew);
  void draw(PixelSize size) const;

  const mpv::Api &api_;
  const std::unique_ptr<GlWorker> worker_;
  const std::shared_ptr<GlTextures> textures_;
  const std::shared_ptr<Mailbox> mailbox_;
  mpv::RenderContext *renderer_{nullptr};
  std::atomic<bool> due_{false};
  std::mutex mutex_;
  PixelSize size_;
  bool resized_{false};
  bool hasFrame_{false};
};

} // namespace rnwebos::expo
