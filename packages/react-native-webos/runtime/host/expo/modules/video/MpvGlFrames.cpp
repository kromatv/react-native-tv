#include "MpvGlFrames.h"

#include "GlTextures.h"
#include "SharedGlContext.h"

#include "platform/HostWindow.h"
#include "threading/MainThread.h"
#include "threading/ThreadName.h"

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
  auto context = SharedGlContext::ofThisThread();
  if (context == nullptr) return nullptr;
  auto frames = std::unique_ptr<MpvGlFrames>(new MpvGlFrames(api, std::move(context), std::move(handler)));
  return frames->start(player) ? std::move(frames) : nullptr;
}

MpvGlFrames::MpvGlFrames(const mpv::Api &api, std::unique_ptr<SharedGlContext> context, Handler handler)
    : api_(api),
      gl_(std::move(context)),
      textures_(std::make_shared<GlTextures>()),
      mailbox_(std::make_shared<Mailbox>(textures_, std::move(handler))) {}

MpvGlFrames::~MpvGlFrames() {
  {
    const std::scoped_lock lock(mutex_);
    closing_ = true;
  }
  changed_.notify_one();
  if (thread_.joinable()) thread_.join();
}

bool MpvGlFrames::start(mpv::Handle *player) {
  std::promise<bool> started;
  auto answer = started.get_future();
  thread_ = std::jthread([this, player, promise = std::move(started)]() mutable { run(player, std::move(promise)); });
  return answer.get();
}

void MpvGlFrames::setSize(PixelSize size) {
  {
    const std::scoped_lock lock(mutex_);
    if (size == size_) return;
    size_ = size;
    resized_ = true;
    if (size == PixelSize{}) hasFrame_ = false;
  }
  changed_.notify_one();
}

void MpvGlFrames::run(mpv::Handle *player, std::promise<bool> started) {
  nameThisThread("rn-video-frames");
  if (!gl_->makeCurrent()) return started.set_value(false);
  auto *renderer = createRenderer(player);
  started.set_value(renderer != nullptr);
  if (renderer != nullptr) {
    drawFrames(renderer);
    api_.renderFree(renderer);
  }
  textures_->close();
  gl_->release();
}

mpv::RenderContext *MpvGlFrames::createRenderer(mpv::Handle *player) const {
  using enum mpv::RenderParamId;
  std::array type{'o', 'p', 'e', 'n', 'g', 'l', '\0'};
  mpv::OpenGlInit init{.getProcAddress = procAddress, .context = nullptr};
  mpv::DrmDisplay display{
      .descriptor = kNoDescriptor,
      .crtc = kNoDescriptor,
      .connector = kNoDescriptor,
      .atomicRequest = nullptr,
      .renderDescriptor = gl_->renderNode()};
  std::array params{
      mpv::RenderParam{ApiType, type.data()},
      mpv::RenderParam{OpenGlInitParams, &init},
      mpv::RenderParam{DrmDisplayV2, &display},
      mpv::RenderParam{End, nullptr}};
  mpv::RenderContext *context = nullptr;
  return api_.renderCreate(&context, player, params.data()) < 0 ? nullptr : context;
}

void MpvGlFrames::drawFrames(mpv::RenderContext *renderer) {
  api_.renderSetUpdateCallback(
      renderer,
      [](void *self) {
        auto &frames = *static_cast<MpvGlFrames *>(self);
        {
          const std::scoped_lock lock(frames.mutex_);
          frames.updated_ = true;
        }
        frames.changed_.notify_one();
      },
      this);
  while (const auto change = nextChange()) {
    const bool isNew = change->updated && (api_.renderUpdate(renderer) & mpv::kUpdateFrame) != 0;
    if (const auto size = sizeDue(isNew, change->resized); size.width > 0 && size.height > 0) draw(renderer, size);
  }
  api_.renderSetUpdateCallback(renderer, nullptr, nullptr);
}

std::optional<MpvGlFrames::Change> MpvGlFrames::nextChange() {
  std::unique_lock lock(mutex_);
  changed_.wait(lock, [this] { return updated_ || resized_ || closing_; });
  if (closing_) return std::nullopt;
  return Change{.updated = std::exchange(updated_, false), .resized = std::exchange(resized_, false)};
}

PixelSize MpvGlFrames::sizeDue(bool isNew, bool isResized) {
  const std::scoped_lock lock(mutex_);
  hasFrame_ = hasFrame_ || isNew;
  return hasFrame_ && (isNew || isResized) ? size_ : PixelSize{};
}

void MpvGlFrames::draw(mpv::RenderContext *renderer, PixelSize size) const {
  auto texture = textures_->take(size);
  if (!texture) return;
  using enum mpv::RenderParamId;
  mpv::OpenGlFramebuffer framebuffer{
      .name = static_cast<int>(texture->framebuffer), .width = size.width, .height = size.height, .format = GL_RGBA8};
  int wait = 0;
  int flip = 0;
  if (std::array params{
          mpv::RenderParam{OpenGlFbo, &framebuffer},
          mpv::RenderParam{FlipY, &flip},
          mpv::RenderParam{BlockForTargetTime, &wait},
          mpv::RenderParam{End, nullptr}};
      api_.render(renderer, params.data()) < 0) {
    return textures_->keep(*texture);
  }
  texture->sign();
  Mailbox::put(mailbox_, *texture);
}

} // namespace rnwebos::expo
