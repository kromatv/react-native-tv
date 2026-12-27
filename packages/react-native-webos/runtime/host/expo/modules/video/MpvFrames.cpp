#include "MpvFrames.h"

#include "threading/MainThread.h"
#include "threading/ThreadName.h"

#include "include/core/SkData.h"
#include "include/core/SkImageInfo.h"

#include <array>
#include <new>
#include <utility>

namespace rnwebos::expo {

namespace {

// What mpv's converter asks of a buffer and of its lines to stay on its fast path.
constexpr std::size_t kAlignment = 64;
constexpr std::size_t kBytesPerPixel = 4;

} // namespace

struct MpvFrames::Mailbox {
  explicit Mailbox(Handler take) : handler(std::move(take)) {}

  static void put(const std::shared_ptr<Mailbox> &mailbox, sk_sp<SkImage> picture) {
    {
      const std::scoped_lock lock(mailbox->mutex);
      if (std::exchange(mailbox->latest, std::move(picture)) != nullptr) return;
    }
    runOnMainThread([weak = std::weak_ptr(mailbox)] {
      if (const auto open = weak.lock()) open->deliver();
    });
  }

  void deliver() {
    sk_sp<SkImage> picture;
    {
      const std::scoped_lock lock(mutex);
      picture = std::exchange(latest, nullptr);
    }
    handler(std::move(picture));
  }

  const Handler handler;
  std::mutex mutex;
  sk_sp<SkImage> latest;
};

std::unique_ptr<MpvFrames> MpvFrames::of(const mpv::Api &api, mpv::Handle *player, Handler handler) {
  using enum mpv::RenderParamId;
  std::array type{'s', 'w', '\0'};
  std::array params{mpv::RenderParam{ApiType, type.data()}, mpv::RenderParam{End, nullptr}};
  mpv::RenderContext *context = nullptr;
  if (api.renderCreate(&context, player, params.data()) < 0) return nullptr;
  return std::unique_ptr<MpvFrames>(new MpvFrames(api, context, std::move(handler)));
}

MpvFrames::MpvFrames(const mpv::Api &api, mpv::RenderContext *context, Handler handler)
    : api_(api), context_(context), mailbox_(std::make_shared<Mailbox>(std::move(handler))), thread_([this] { run(); }) {
  api_.renderSetUpdateCallback(
      context_,
      [](void *self) {
        auto &frames = *static_cast<MpvFrames *>(self);
        {
          const std::scoped_lock lock(frames.mutex_);
          frames.updated_ = true;
        }
        frames.changed_.notify_one();
      },
      this);
}

MpvFrames::~MpvFrames() {
  api_.renderSetUpdateCallback(context_, nullptr, nullptr);
  {
    const std::scoped_lock lock(mutex_);
    closing_ = true;
  }
  changed_.notify_one();
  thread_.join();
  api_.renderFree(context_);
}

void MpvFrames::setSize(PixelSize size) {
  {
    const std::scoped_lock lock(mutex_);
    if (size == size_) return;
    size_ = size;
    resized_ = true;
    if (size == PixelSize{}) hasFrame_ = false;
  }
  changed_.notify_one();
}

void MpvFrames::run() {
  nameThisThread("rn-video-frames");
  while (const auto change = nextChange()) {
    const bool isNew = change->updated && (api_.renderUpdate(context_) & mpv::kUpdateFrame) != 0;
    if (auto picture = render(sizeDue(isNew, change->resized))) Mailbox::put(mailbox_, std::move(picture));
  }
}

std::optional<MpvFrames::Change> MpvFrames::nextChange() {
  std::unique_lock lock(mutex_);
  changed_.wait(lock, [this] { return updated_ || resized_ || closing_; });
  if (closing_) return std::nullopt;
  return Change{.updated = std::exchange(updated_, false), .resized = std::exchange(resized_, false)};
}

PixelSize MpvFrames::sizeDue(bool isNew, bool isResized) {
  const std::scoped_lock lock(mutex_);
  hasFrame_ = hasFrame_ || isNew;
  return hasFrame_ && (isNew || isResized) ? size_ : PixelSize{};
}

sk_sp<SkImage> MpvFrames::render(PixelSize size) const {
  if (size.width <= 0 || size.height <= 0) return nullptr;
  std::array dimensions{size.width, size.height};
  std::array format{'r', 'g', 'b', '0', '\0'};
  std::size_t stride = (static_cast<std::size_t>(size.width) * kBytesPerPixel + kAlignment - 1) / kAlignment * kAlignment;
  const auto bytes = stride * static_cast<std::size_t>(size.height);
  void *pixels = ::operator new(bytes, std::align_val_t{kAlignment}, std::nothrow);
  if (pixels == nullptr) return nullptr;
  const auto release = [](const void *, void *buffer) { ::operator delete(buffer, std::align_val_t{kAlignment}); };
  auto data = SkData::MakeWithProc(pixels, bytes, release, pixels);
  using enum mpv::RenderParamId;
  std::array params{
      mpv::RenderParam{SoftwareSize, dimensions.data()},
      mpv::RenderParam{SoftwareFormat, format.data()},
      mpv::RenderParam{SoftwareStride, &stride},
      mpv::RenderParam{SoftwarePointer, pixels},
      mpv::RenderParam{End, nullptr}};
  if (api_.render(context_, params.data()) < 0) return nullptr;
  const auto info = SkImageInfo::Make(size.width, size.height, kRGB_888x_SkColorType, kOpaque_SkAlphaType);
  return SkImages::RasterFromData(info, std::move(data), stride);
}

} // namespace rnwebos::expo
