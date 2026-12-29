#pragma once

#include "views/PixelGeometry.h"

#include <GLES3/gl3.h>

#include <memory>
#include <mutex>
#include <optional>
#include <vector>

namespace rnwebos::expo {

/// A texture one OpenGL context draws and another one shows.
struct GlTexture {
  unsigned int name{0};
  /// Belongs to the context that draws.
  unsigned int framebuffer{0};
  PixelSize size;
  GLsync drawn{nullptr};

  /// Marks what the current context has asked of the texture so far.
  void sign();
  /// Holds what the current context asks next until the marked work is done.
  void wait();
};

/// The textures a video's frames go round in. One thread draws them and closes
/// this, the main thread shows them; a texture leaves with `take`, and comes
/// back unseen with `keep` or shown with `giveBack`.
class GlTextures final {
 public:
  GlTextures() = default;
  ~GlTextures();

  GlTextures(const GlTextures &) = delete;
  GlTextures &operator=(const GlTextures &) = delete;

  /// A texture nobody shows, of `size`. None when the GPU has no room.
  std::optional<GlTexture> take(PixelSize size);
  void keep(GlTexture texture);
  /// Main thread only, with the window's context current.
  void giveBack(GlTexture texture);
  /// Frees every texture that is back, and each later one as it comes back.
  void close();

 private:
  std::mutex mutex_;
  std::vector<GlTexture> free_;
  bool closed_{false};
};

} // namespace rnwebos::expo
