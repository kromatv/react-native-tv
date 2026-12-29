#pragma once

#include "MpvLibrary.h"
#include "MpvPictures.h"

#include "include/core/SkImage.h"
#include "include/core/SkRefCnt.h"

#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

namespace rnwebos::expo {

class GlTextures;
class SharedGlContext;

/// The pictures of one mpv player drawn by the GPU: a thread with an OpenGL ES
/// context that shares the window's draws each frame into a texture, straight
/// from the hardware decoder's memory where there is one, and hands the texture
/// over on the main thread. No picture ever goes through the processor's
/// memory. Made, resized and destroyed on the main thread.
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

  struct Change {
    bool updated;
    bool resized;
  };

  MpvGlFrames(const mpv::Api &api, std::unique_ptr<SharedGlContext> context, Handler handler);

  bool start(mpv::Handle *player);
  void run(mpv::Handle *player, std::promise<bool> started);
  mpv::RenderContext *createRenderer(mpv::Handle *player) const;
  void drawFrames(mpv::RenderContext *renderer);
  /// Waits for mpv or for `setSize`; nothing once this is being destroyed.
  std::optional<Change> nextChange();
  /// The size to draw at, empty when there is nothing new to draw.
  PixelSize sizeDue(bool isNew, bool isResized);
  void draw(mpv::RenderContext *renderer, PixelSize size) const;

  const mpv::Api &api_;
  const std::unique_ptr<SharedGlContext> gl_;
  const std::shared_ptr<GlTextures> textures_;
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
