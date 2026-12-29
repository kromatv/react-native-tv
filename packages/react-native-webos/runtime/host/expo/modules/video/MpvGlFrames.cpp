#include "MpvGlFrames.h"

#include "GlTextures.h"
#include "GlWorker.h"

#include "platform/HostWindow.h"
#include "threading/MainThread.h"

#include "include/core/SkColorSpace.h"
#include "include/gpu/ganesh/GrBackendSurface.h"
#include "include/gpu/ganesh/SkImageGanesh.h"
#include "include/gpu/ganesh/gl/GrGLBackendSurface.h"

#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include <array>
#include <bit>
#include <optional>
#include <utility>

namespace rnwebos::expo {

namespace {

constexpr int kNoDescriptor = -1;

void *procAddress(void * /*context*/, const char *name) {
  return std::bit_cast<void *>(eglGetProcAddress(name));
}

struct Borrowed {
  std::shared_ptr<GlTextures> textures;
  GlTexture texture;
};

sk_sp<SkImage> imageOf(const std::shared_ptr<GlTextures> &textures, const GlTexture &texture) {
  auto *window = HostWindow::current();
  if (window == nullptr) {
    textures->keep(texture);
    return nullptr;
  }
  const GrGLTextureInfo info{.fTarget = GL_TEXTURE_2D, .fID = texture.name, .fFormat = GL_RGBA8};
  const auto backend = GrBackendTextures::MakeGL(texture.size.width, texture.size.height, skgpu::Mipmapped::kNo, info);
  return SkImages::BorrowTextureFrom(
      &window->gpu(),
      backend,
      kTopLeft_GrSurfaceOrigin,
      kRGBA_8888_SkColorType,
      kOpaque_SkAlphaType,
      SkColorSpace::MakeSRGB(),
      [](void *context) {
        const std::unique_ptr<Borrowed> borrowed(static_cast<Borrowed *>(context));
        borrowed->textures->giveBack(borrowed->texture);
      },
      new Borrowed{.textures = textures, .texture = texture});
}

} // namespace

struct MpvGlFrames::Mailbox {
  Mailbox(std::shared_ptr<GlTextures> all, Handler take) : textures(std::move(all)), handler(std::move(take)) {}

  static void put(const std::shared_ptr<Mailbox> &mailbox, GlTexture texture) {
    std::optional<GlTexture> missed;
    {
      const std::scoped_lock lock(mailbox->mutex);
      missed = std::exchange(mailbox->latest, texture);
    }
    if (missed) return mailbox->textures->keep(*missed);
    runOnMainThread([weak = std::weak_ptr(mailbox)] {
      if (const auto open = weak.lock()) open->deliver();
    });
  }

  void deliver() {
    std::optional<GlTexture> texture;
    {
      const std::scoped_lock lock(mutex);
      texture = std::exchange(latest, std::nullopt);
    }
    if (!texture) return;
    texture->wait();
    if (auto picture = imageOf(textures, *texture)) handler(std::move(picture));
  }

  const std::shared_ptr<GlTextures> textures;
  const Handler handler;
  std::mutex mutex;
  std::optional<GlTexture> latest;
};

std::unique_ptr<MpvGlFrames> MpvGlFrames::of(const mpv::Api &api, mpv::Handle *player, Handler handler) {
  auto worker = GlWorker::ofThisThread();
  if (worker == nullptr) return nullptr;
  auto frames = std::unique_ptr<MpvGlFrames>(new MpvGlFrames(api, std::move(worker), std::move(handler)));
  return frames->open(player) ? std::move(frames) : nullptr;
}

MpvGlFrames::MpvGlFrames(const mpv::Api &api, std::unique_ptr<GlWorker> worker, Handler handler)
    : api_(api),
      worker_(std::move(worker)),
      textures_(std::make_shared<GlTextures>()),
      mailbox_(std::make_shared<Mailbox>(textures_, std::move(handler))) {}

MpvGlFrames::~MpvGlFrames() {
  if (renderer_ != nullptr) api_.renderSetUpdateCallback(renderer_, nullptr, nullptr);
  worker_->runAndWait([this] { close(); });
}

void MpvGlFrames::setSize(PixelSize size) {
  {
    const std::scoped_lock lock(mutex_);
    if (size == size_) return;
    size_ = size;
    resized_ = true;
    if (size == PixelSize{}) hasFrame_ = false;
  }
  drawSoon();
}

bool MpvGlFrames::open(mpv::Handle *player) {
  using enum mpv::RenderParamId;
  worker_->runAndWait([this, player] {
    std::array type{'o', 'p', 'e', 'n', 'g', 'l', '\0'};
    mpv::OpenGlInit init{.getProcAddress = procAddress, .context = nullptr};
    mpv::DrmDisplay display{
        .descriptor = kNoDescriptor,
        .crtc = kNoDescriptor,
        .connector = kNoDescriptor,
        .atomicRequest = nullptr,
        .renderDescriptor = worker_->renderNode()};
    std::array params{
        mpv::RenderParam{ApiType, type.data()},
        mpv::RenderParam{OpenGlInitParams, &init},
        mpv::RenderParam{DrmDisplayV2, &display},
        mpv::RenderParam{End, nullptr}};
    if (api_.renderCreate(&renderer_, player, params.data()) < 0) renderer_ = nullptr;
  });
  if (renderer_ == nullptr) return false;
  api_.renderSetUpdateCallback(renderer_, [](void *self) { static_cast<MpvGlFrames *>(self)->drawSoon(); }, this);
  return true;
}

void MpvGlFrames::close() {
  if (renderer_ != nullptr) api_.renderFree(renderer_);
  textures_->close();
}

void MpvGlFrames::drawSoon() {
  if (!due_.exchange(true)) worker_->run([this] { drawDue(); });
}

void MpvGlFrames::drawDue() {
  due_ = false;
  const bool isNew = (api_.renderUpdate(renderer_) & mpv::kUpdateFrame) != 0;
  if (const auto size = sizeDue(isNew); size.width > 0 && size.height > 0) draw(size);
}

PixelSize MpvGlFrames::sizeDue(bool isNew) {
  const std::scoped_lock lock(mutex_);
  const bool isResized = std::exchange(resized_, false);
  hasFrame_ = hasFrame_ || isNew;
  return hasFrame_ && (isNew || isResized) ? size_ : PixelSize{};
}

void MpvGlFrames::draw(PixelSize size) const {
  using enum mpv::RenderParamId;
  auto texture = textures_->take(size);
  if (!texture) return;
  mpv::OpenGlFramebuffer framebuffer{
      .name = static_cast<int>(texture->framebuffer), .width = size.width, .height = size.height, .format = GL_RGBA8};
  int wait = 0;
  int flip = 0;
  if (std::array params{
          mpv::RenderParam{OpenGlFbo, &framebuffer},
          mpv::RenderParam{FlipY, &flip},
          mpv::RenderParam{BlockForTargetTime, &wait},
          mpv::RenderParam{End, nullptr}};
      api_.render(renderer_, params.data()) < 0) {
    return textures_->keep(*texture);
  }
  texture->sign();
  Mailbox::put(mailbox_, *texture);
}

} // namespace rnwebos::expo
