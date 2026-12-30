#include "PictureWindow.h"

#include "HostWindow.h"
#include "WindowSurface.h"
#if defined(__APPLE__)
#include "PictureSpaces.h"
#endif

#include "include/core/SkSamplingOptions.h"

#include <EGL/egl.h>
#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <format>
#include <utility>

namespace rnwebos {

namespace {

constexpr float kMargin = 24;
constexpr float kGripWidth = 18;
constexpr std::chrono::milliseconds kControlsStay{2500};
constexpr std::chrono::milliseconds kControlsPeriod{250};
constexpr SDL_WindowFlags kFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN | SDL_WINDOW_BORDERLESS | SDL_WINDOW_RESIZABLE |
                                   SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_UTILITY | SDL_WINDOW_HIGH_PIXEL_DENSITY;

PictureWindow *&openPicture() {
  static PictureWindow *picture = nullptr;
  return picture;
}

int scaled(float points, float scale) {
  return static_cast<int>(std::lround(points * scale));
}

PixelPoint pointerOnDesktop() {
  float x = 0;
  float y = 0;
  SDL_GetGlobalMouseState(&x, &y);
  return {.x = static_cast<int>(std::lround(x)), .y = static_cast<int>(std::lround(y))};
}

// A Wayland window does not know its place: only the compositor moves and resizes it.
bool isPlacedByCompositor() {
  const char *driver = SDL_GetCurrentVideoDriver();
  return driver != nullptr && std::strcmp(driver, "wayland") == 0;
}

SkRect fitted(const SkImage &picture, PixelSize size) {
  const auto width = static_cast<float>(size.width);
  const auto height = static_cast<float>(size.height);
  const float scale = std::min(width / static_cast<float>(picture.width()), height / static_cast<float>(picture.height()));
  const float drawnWidth = static_cast<float>(picture.width()) * scale;
  const float drawnHeight = static_cast<float>(picture.height()) * scale;
  return SkRect::MakeXYWH((width - drawnWidth) / 2, (height - drawnHeight) / 2, drawnWidth, drawnHeight);
}

SDL_HitTestResult resizeResult(PictureGrip grip) {
  switch (grip) {
    case PictureGrip::TopLeft:
      return SDL_HITTEST_RESIZE_TOPLEFT;
    case PictureGrip::TopRight:
      return SDL_HITTEST_RESIZE_TOPRIGHT;
    case PictureGrip::BottomLeft:
      return SDL_HITTEST_RESIZE_BOTTOMLEFT;
    case PictureGrip::BottomRight:
      return SDL_HITTEST_RESIZE_BOTTOMRIGHT;
    default:
      return SDL_HITTEST_DRAGGABLE;
  }
}

} // namespace

PictureWindow::PictureWindow(PixelSize picture, Owner owner) : owner_(std::move(owner)) {
  auto *app = HostWindow::current();
  if (app == nullptr) throw HostWindowError("The app has no window");
  SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");
  // A Mac keeps the first click on a window behind the others for itself.
  SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
  const auto display = SDL_GetDisplayForWindow(app->sdlWindow());
  SDL_Rect usable{};
  SDL_GetDisplayUsableBounds(display, &usable);
  const PixelRect screen{.x = usable.x, .y = usable.y, .width = usable.w, .height = usable.h};
  const auto place = pictureCornerOf(screen, picture, scaled(kMargin, SDL_GetDisplayContentScale(display)));
  window_ = SDL_CreateWindow(SDL_GetWindowTitle(app->sdlWindow()), place.width, place.height, kFlags);
  if (window_ == nullptr) throw HostWindowError(std::format("Cannot open a window for the film: {}", SDL_GetError()));
  SDL_SetWindowPosition(window_, place.x, place.y);
  if (isPlacedByCompositor()) SDL_SetWindowHitTest(window_, hitTest, this);
#if defined(__APPLE__)
  showOnEverySpace(window_);
#endif
  openPicture() = this;
}

PictureWindow::~PictureWindow() {
  openPicture() = nullptr;
  MainLoop::get().removeTimer(clock_);
  surface_.reset();
  SDL_DestroyWindow(window_);
  SDL_ResetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH);
  SDL_ResetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN);
}

bool PictureWindow::takes(const SDL_Event &event) {
  auto *open = openPicture();
  return open != nullptr && SDL_GetWindowFromEvent(&event) == open->window_ && open->handleEvent(event);
}

SDL_HitTestResult PictureWindow::hitTest(SDL_Window * /*window*/, const SDL_Point *area, void *self) {
  const auto &picture = *static_cast<PictureWindow *>(self);
  const auto point = picture.inPixels(static_cast<float>(area->x), static_cast<float>(area->y));
  if (pictureButtonAt(picture.size_, picture.scale(), point) != PictureButton::None) return SDL_HITTEST_NORMAL;
  return resizeResult(pictureGripAt(picture.size_, point, scaled(kGripWidth, picture.scale())));
}

void PictureWindow::show(sk_sp<SkImage> picture) {
  picture_ = std::move(picture);
  draw();
}

void PictureWindow::hide() {
  SDL_HideWindow(window_);
}

bool PictureWindow::handleEvent(const SDL_Event &event) {
  switch (event.type) {
    case SDL_EVENT_WINDOW_MOUSE_ENTER:
      if (clock_ == 0) follow();
      return true;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
      if (!drag_) leave();
      return true;
    case SDL_EVENT_MOUSE_MOTION:
      pointer_ = inPixels(event.motion.x, event.motion.y);
      pointerMoved();
      return true;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      pointer_ = inPixels(event.button.x, event.button.y);
      pointerPressed(event.button);
      return true;
    case SDL_EVENT_MOUSE_BUTTON_UP:
      pointer_ = inPixels(event.button.x, event.button.y);
      pointerReleased();
      return true;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_EXPOSED:
      draw();
      return true;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      owner_.close();
      return true;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
      // The app's, which stays in use while the film floats.
      return false;
    default:
      return true;
  }
}

void PictureWindow::pointerMoved() {
  movedAt_ = Clock::now();
  SDL_ShowCursor();
  if (drag_) return drag();
  if (clock_ == 0) return follow();
  draw();
}

void PictureWindow::pointerPressed(const SDL_MouseButtonEvent &press) {
  if (press.button != SDL_BUTTON_LEFT) return;
  pressed_ = pictureButtonAt(size_, scale(), pointer_);
  if (pressed_ != PictureButton::None) return;
  if (press.clicks == 2) return owner_.expand();
  const auto grip = pictureGripAt(size_, pointer_, scaled(kGripWidth, scale()));
  drag_ = Drag{.grip = grip, .from = pointerOnDesktop(), .place = place()};
}

void PictureWindow::pointerReleased() {
  drag_.reset();
  const SDL_Point at{.x = pointer_.x, .y = pointer_.y};
  const SDL_Rect window{.x = 0, .y = 0, .w = size_.width, .h = size_.height};
  if (!SDL_PointInRect(&at, &window)) leave();
  const auto pressed = std::exchange(pressed_, PictureButton::None);
  if (pressed == pictureButtonAt(size_, scale(), pointer_)) press(pressed);
}

void PictureWindow::press(PictureButton button) const {
  switch (button) {
    case PictureButton::Toggle:
      return owner_.toggle();
    case PictureButton::Close:
      return owner_.close();
    case PictureButton::Expand:
      return owner_.expand();
    case PictureButton::None:
      return;
  }
}

void PictureWindow::drag() {
  const auto now = pointerOnDesktop();
  const PixelPoint by{.x = now.x - drag_->from.x, .y = now.y - drag_->from.y};
  const auto to = draggedPicture(drag_->place, drag_->grip, by, screen());
  const auto from = place();
  if (to.width != from.width || to.height != from.height) SDL_SetWindowSize(window_, to.width, to.height);
  if (to.x != from.x || to.y != from.y) SDL_SetWindowPosition(window_, to.x, to.y);
}

void PictureWindow::follow() {
  clock_ = MainLoop::get().addTimer(kControlsPeriod, [this] { follow(); });
  // A Mac tells an app behind another one that the pointer came and went, and not that it moved.
  if (const auto now = pointerOnDesktop(); now != std::exchange(seen_, now)) {
    const auto window = place();
    pointer_ = inPixels(static_cast<float>(now.x - window.x), static_cast<float>(now.y - window.y));
    movedAt_ = Clock::now();
  }
  draw();
}

void PictureWindow::leave() {
  MainLoop::get().removeTimer(std::exchange(clock_, 0));
  draw();
}

bool PictureWindow::hasControls() const {
  return clock_ != 0 && Clock::now() - movedAt_ < kControlsStay;
}

PixelPoint PictureWindow::inPixels(float x, float y) const {
  return {.x = scaled(x, density()), .y = scaled(y, density())};
}

PixelRect PictureWindow::place() const {
  PixelRect place;
  SDL_GetWindowPosition(window_, &place.x, &place.y);
  SDL_GetWindowSize(window_, &place.width, &place.height);
  return place;
}

PixelRect PictureWindow::screen() const {
  SDL_Rect usable{};
  SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(window_), &usable);
  return {.x = usable.x, .y = usable.y, .width = usable.w, .height = usable.h};
}

float PictureWindow::density() const {
  return std::max(1.0F, SDL_GetWindowPixelDensity(window_));
}

float PictureWindow::scale() const {
  return std::max(1.0F, SDL_GetWindowDisplayScale(window_));
}

void PictureWindow::draw() {
  auto *app = HostWindow::current();
  if (app == nullptr) return;
  const auto context = SDL_GL_GetCurrentContext();
  app->flush();
  if (!SDL_GL_MakeCurrent(window_, context)) return;
  followSize();
  if (surface_ != nullptr) {
    paint(*surface_->getCanvas());
    app->gpu().flushAndSubmit(surface_.get());
    SDL_GL_SwapWindow(window_);
  }
  SDL_GL_MakeCurrent(app->sdlWindow(), context);
  if (!std::exchange(isShown_, true)) SDL_ShowWindow(window_);
}

void PictureWindow::followSize() {
  PixelSize size;
  SDL_GetWindowSizeInPixels(window_, &size.width, &size.height);
  if (size == size_ && surface_ != nullptr) return;
  // The app's window paces the display already: a second wait would halve its frames.
  SDL_GL_SetSwapInterval(0);
  // As in HostWindow::followDisplay.
  eglWaitNative(EGL_CORE_NATIVE_ENGINE);
  size_ = size;
  surface_ = windowSurface(HostWindow::current()->gpu(), size_);
}

void PictureWindow::paint(SkCanvas &canvas) const {
  canvas.clear(SK_ColorBLACK);
  if (picture_ != nullptr) {
    canvas.drawImageRect(picture_, fitted(*picture_, size_), SkSamplingOptions(SkFilterMode::kLinear, SkMipmapMode::kNone));
  }
  if (hasControls()) drawPictureControls(canvas, size_, scale(), owner_.film(), pictureButtonAt(size_, scale(), pointer_));
}

} // namespace rnwebos
