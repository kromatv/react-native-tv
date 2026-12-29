#include "GlTextures.h"

#include <utility>

namespace rnwebos::expo {

namespace {

void destroy(GlTexture &texture) {
  if (texture.drawn != nullptr) glDeleteSync(texture.drawn);
  if (texture.framebuffer != 0) glDeleteFramebuffers(1, &texture.framebuffer);
  glDeleteTextures(1, &texture.name);
  texture = {};
}

std::optional<GlTexture> make(PixelSize size) {
  GlTexture texture{.size = size};
  glGenTextures(1, &texture.name);
  glBindTexture(GL_TEXTURE_2D, texture.name);
  glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, size.width, size.height);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glBindTexture(GL_TEXTURE_2D, 0);
  glGenFramebuffers(1, &texture.framebuffer);
  glBindFramebuffer(GL_FRAMEBUFFER, texture.framebuffer);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture.name, 0);
  const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  if (complete) return texture;
  destroy(texture);
  return std::nullopt;
}

} // namespace

void GlTexture::sign() {
  if (drawn != nullptr) glDeleteSync(drawn);
  drawn = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
  // Another context can only wait for a fence that has left this one.
  glFlush();
}

void GlTexture::wait() {
  if (drawn == nullptr) return;
  glWaitSync(drawn, 0, GL_TIMEOUT_IGNORED);
  glDeleteSync(std::exchange(drawn, nullptr));
}

GlTextures::~GlTextures() = default;

std::optional<GlTexture> GlTextures::take(PixelSize size) {
  std::vector<GlTexture> outgrown;
  std::optional<GlTexture> found;
  {
    const std::scoped_lock lock(mutex_);
    for (auto &texture : std::exchange(free_, {})) {
      if (texture.size != size) {
        outgrown.push_back(texture);
      } else if (!found) {
        found = texture;
      } else {
        free_.push_back(texture);
      }
    }
  }
  for (auto &texture : outgrown) destroy(texture);
  if (!found) return make(size);
  found->wait();
  return found;
}

void GlTextures::keep(GlTexture texture) {
  const std::scoped_lock lock(mutex_);
  free_.push_back(texture);
}

void GlTextures::giveBack(GlTexture texture) {
  const std::scoped_lock lock(mutex_);
  if (closed_) {
    // The framebuffer went with the context it belongs to.
    texture.framebuffer = 0;
    destroy(texture);
    return;
  }
  texture.sign();
  free_.push_back(texture);
}

void GlTextures::close() {
  const std::scoped_lock lock(mutex_);
  closed_ = true;
  for (auto &texture : free_) destroy(texture);
  free_.clear();
}

} // namespace rnwebos::expo
