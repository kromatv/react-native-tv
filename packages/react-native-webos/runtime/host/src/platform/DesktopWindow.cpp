#include "DesktopWindow.h"

#include "../logging/Log.h"
#include "BareWindow.h"
#include "MainLoop.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <memory>
#include <utility>

namespace rnwebos {

namespace {

constexpr SDL_WindowFlags kNotInPlace = SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED | SDL_WINDOW_FULLSCREEN;

PixelRect usableArea(SDL_DisplayID display) {
  SDL_Rect area{};
  SDL_GetDisplayUsableBounds(display, &area);
  return {.x = area.x, .y = area.y, .width = area.w, .height = area.h};
}

std::vector<PixelRect> usableAreas() {
  int count = 0;
  const std::unique_ptr<SDL_DisplayID, decltype(&SDL_free)> displays(SDL_GetDisplays(&count), &SDL_free);
  std::vector<PixelRect> areas;
  for (int index = 0; index < count; ++index) areas.push_back(usableArea(displays.get()[index]));
  return areas;
}

// Windows and X11 count a window in pixels, and say how many make a point
// (docs/reference/windows-computer.md, section 2).
PixelSize scaled(PixelSize points, SDL_DisplayID display) {
  const float scale = std::max(1.0F, SDL_GetDisplayContentScale(display));
  return {
      .width = static_cast<int>(std::lround(static_cast<float>(points.width) * scale)),
      .height = static_cast<int>(std::lround(static_cast<float>(points.height) * scale))};
}

bool asksForFullscreen(const SDL_KeyboardEvent &key) {
  return key.scancode == SDL_SCANCODE_F11 || (key.scancode == SDL_SCANCODE_RETURN && (key.mod & SDL_KMOD_ALT) != 0);
}

// SDL hands an event out before its loop returns only to a watch.
bool drawWhileDragged(void * /*window*/, SDL_Event *event) {
  if (event->type != SDL_EVENT_WINDOW_EXPOSED || event->window.data1 == 0) return true;
  if (MainLoop::get().isMainThread()) MainLoop::get().iterateWithin(*event);
  return true;
}

} // namespace

DesktopWindow::DesktopWindow(const WindowConfig &config, std::filesystem::path file)
    : minimum_(config.minimum), hasBorders_(config.hasBorders), file_(std::move(file)) {
  if (const auto left = readWindowPlace(file_); hasBorders_ && left && isReachable(left->area, usableAreas())) {
    place_ = *left;
  } else {
    isFirstStart_ = true;
    const auto display = SDL_GetPrimaryDisplay();
    place_.area = centeredIn(usableArea(display), scaled(config.size, display));
  }
}

DesktopWindow::~DesktopWindow() {
  SDL_RemoveEventWatch(drawWhileDragged, this);
  remember();
  if (hasBorders_) writeWindowPlace(file_, place_);
}

PixelSize DesktopWindow::size() const {
  return {.width = place_.area.width, .height = place_.area.height};
}

SDL_WindowFlags DesktopWindow::flags() const {
  if (!hasBorders_) return SDL_WINDOW_HIDDEN | bareWindowFlags();
  return SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | (place_.maximized ? SDL_WINDOW_MAXIMIZED : 0);
}

void DesktopWindow::adopt(SDL_Window *window) {
  window_ = window;
  if (hasBorders_) {
    dressTitleBar(window_, scheme_);
    if (isFirstStart_) leaveRoomForBorders();
  } else {
    dressBareWindow(window_);
    SDL_SetWindowHitTest(window_, hitTest, this);
  }
  SDL_SetWindowPosition(window_, place_.area.x, place_.area.y);
  const auto minimum = scaled(minimum_, SDL_GetDisplayForWindow(window_));
  SDL_SetWindowMinimumSize(window_, minimum.width, minimum.height);
  if (place_.fullscreen) SDL_SetWindowFullscreen(window_, true);
  SDL_AddEventWatch(drawWhileDragged, this);
}

void DesktopWindow::setColorScheme(ColorScheme scheme) {
  scheme_ = scheme;
  if (hasBorders_) dressTitleBar(window_, scheme_);
}

void DesktopWindow::leaveRoomForBorders() {
  WindowBorders borders;
  if (!SDL_GetWindowBordersSize(window_, &borders.top, &borders.left, &borders.bottom, &borders.right)) return;
  auto &area = place_.area;
  area = centeredIn(insideBorders(usableArea(SDL_GetPrimaryDisplay()), borders), size());
  SDL_SetWindowSize(window_, area.width, area.height);
}

void DesktopWindow::show() {
  if (std::exchange(isShown_, true)) return;
  SDL_ShowWindow(window_);
  SDL_RaiseWindow(window_);
}

void DesktopWindow::finishPicture(SkCanvas &canvas, PixelSize size) const {
  if (!hasBorders_) cutCorners(canvas, size, SDL_GetWindowDisplayScale(window_));
}

void DesktopWindow::setGrip(Grip isGrip) {
  isGrip_ = std::move(isGrip);
}

SDL_HitTestResult DesktopWindow::hitTest(SDL_Window *window, const SDL_Point *area, void *self) {
  const auto &desktop = *static_cast<DesktopWindow *>(self);
  const float density = SDL_GetWindowPixelDensity(window);
  const SkPoint point{static_cast<float>(area->x) * density, static_cast<float>(area->y) * density};
  return desktop.isGrip_ && desktop.isGrip_(point) ? SDL_HITTEST_DRAGGABLE : SDL_HITTEST_NORMAL;
}

bool DesktopWindow::handleEvent(const SDL_Event &event) {
  if (!hasBorders_) return false;
  switch (event.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
      if (!asksForFullscreen(event.key)) return false;
      if (event.key.down && !event.key.repeat) toggleFullscreen();
      return true;
    case SDL_EVENT_WINDOW_MOVED:
    case SDL_EVENT_WINDOW_RESIZED:
    case SDL_EVENT_WINDOW_MAXIMIZED:
    case SDL_EVENT_WINDOW_RESTORED:
    case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
    case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
      remember();
      return false;
    case SDL_EVENT_SYSTEM_THEME_CHANGED:
      // SDL gave the title bar the system's colors just before.
      dressTitleBar(window_, scheme_);
      return false;
    default:
      return false;
  }
}

void DesktopWindow::backAtRoot() {
  if (isFullscreen()) toggleFullscreen();
}

bool DesktopWindow::isFullscreen() const {
  return (SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN) != 0;
}

void DesktopWindow::toggleFullscreen() {
  if (SDL_SetWindowFullscreen(window_, !isFullscreen())) return;
  log(LogLevel::Warning, std::format("Cannot change the window to full screen or back: {}", SDL_GetError()));
}

void DesktopWindow::remember() {
  if (window_ == nullptr || !isShown_) return;
  const auto flags = SDL_GetWindowFlags(window_);
  if ((flags & SDL_WINDOW_MINIMIZED) != 0) return;
  place_.fullscreen = (flags & SDL_WINDOW_FULLSCREEN) != 0;
  if (!place_.fullscreen) place_.maximized = (flags & SDL_WINDOW_MAXIMIZED) != 0;
  if ((flags & kNotInPlace) != 0) return;
  auto &area = place_.area;
  SDL_GetWindowPosition(window_, &area.x, &area.y);
  SDL_GetWindowSize(window_, &area.width, &area.height);
}

} // namespace rnwebos
