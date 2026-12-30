#include "PointerInput.h"

#include "../views/ComponentView.h"

#include <react/renderer/components/view/PointerEvent.h>
#include <react/renderer/components/view/TouchEventEmitter.h>
#include <react/renderer/components/view/ViewProps.h>

#include <algorithm>
#include <chrono>
#include <memory>

namespace rnwebos {

namespace {

using facebook::react::Float;
using facebook::react::Tag;
using facebook::react::TouchEventEmitter;
using facebook::react::ViewEvents;

constexpr int kPointerId = 1;
// A little longer than a view glides (`ScrollAnimation`).
constexpr std::chrono::milliseconds kGlide{300};

std::shared_ptr<const TouchEventEmitter> emitterOf(const ComponentView &view) {
  return std::dynamic_pointer_cast<const TouchEventEmitter>(view.eventEmitter());
}

bool listensTo(const ComponentView &view, ViewEvents::Offset bubbled, ViewEvents::Offset captured) {
  if (!view.props()) return false;
  const auto &events = static_cast<const facebook::react::ViewProps &>(*view.props()).events;
  return events[bubbled] || events[captured];
}

facebook::react::Point points(SkPoint pixels, const ComponentView &view) {
  const auto scale = view.layoutMetrics().pointScaleFactor > 0 ? view.layoutMetrics().pointScaleFactor : 1;
  return {.x = pixels.x() / scale, .y = pixels.y() / scale};
}

facebook::react::Point points(const WheelTravel &travel, const ComponentView &view) {
  if (travel.unit == WheelTravel::Unit::Pixels) return points(travel.distance, view);
  return {.x = travel.distance.x(), .y = travel.distance.y()};
}

bool scroll(ComponentView &view, const WheelTravel &travel) {
  const auto delta = points(travel, view);
  return travel.isNotched ? view.glideByWheel(delta) : view.scrollByWheel(delta);
}

facebook::react::PointerEvent pointerEvent(const ComponentView &view, SkPoint window, SkPoint local, bool down) {
  facebook::react::PointerEvent event{};
  event.pointerId = kPointerId;
  event.pointerType = "mouse";
  event.clientPoint = points(window, view);
  event.screenPoint = event.clientPoint;
  event.offsetPoint = points(local, view);
  event.pressure = down ? 0.5f : 0;
  event.width = 1;
  event.height = 1;
  event.buttons = down ? 1 : 0;
  event.button = -1;
  event.isPrimary = true;
  event.timeStamp = facebook::react::HighResTimeStamp::now();
  return event;
}

facebook::react::TouchEvent touchEvent(const ComponentView &view, SkPoint window, SkPoint local, bool ended) {
  facebook::react::Touch touch{};
  touch.pagePoint = points(window, view);
  touch.screenPoint = touch.pagePoint;
  touch.offsetPoint = points(local, view);
  touch.identifier = kPointerId;
  touch.target = view.tag();
  touch.force = ended ? 0 : 1;
  touch.timeStamp = facebook::react::HighResTimeStamp::now();
  touch.timestamp = static_cast<Float>(
      std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count());
  facebook::react::TouchEvent event{};
  event.changedTouches.insert(touch);
  if (!ended) {
    event.touches.insert(touch);
    event.targetTouches.insert(touch);
  }
  return event;
}

std::vector<Tag> pathTo(const ComponentView *view) {
  std::vector<Tag> path;
  for (; view != nullptr; view = view->parent()) path.push_back(view->tag());
  std::ranges::reverse(path);
  return path;
}

} // namespace

PointerInput::PointerInput(Scene &scene, ViewFinder findView) : scene_(scene), findView_(std::move(findView)) {
  listenToWheels();
}

PointerInput::~PointerInput() {
  forgetGlide();
}

void PointerInput::scrollByDragging() {
  drag_ = std::make_unique<DragScroll>([this](SkPoint from, SkVector delta) {
    return scrollAt(from, {.distance = delta, .unit = WheelTravel::Unit::Pixels}) != nullptr;
  });
}

PointerInput::Target PointerInput::targetAt(SkPoint point) const {
  Target target;
  target.view = scene_.viewAt(point, &target.local);
  return target;
}

bool PointerInput::isPressable(SkPoint point) const {
  using enum ViewEvents::Offset;
  for (const auto *view = targetAt(point).view; view != nullptr; view = view->parent()) {
    if (listensTo(*view, StartShouldSetResponder, StartShouldSetResponderCapture) || listensTo(*view, Click, ClickCapture)) return true;
  }
  return false;
}

bool PointerInput::handleEvent(const SDL_Event &event) {
  switch (event.type) {
    case SDL_EVENT_MOUSE_MOTION:
      moveTo({event.motion.x, event.motion.y});
      return true;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      if (event.button.button == SDL_BUTTON_LEFT) press({event.button.x, event.button.y});
      return true;
    case SDL_EVENT_MOUSE_BUTTON_UP:
      if (event.button.button == SDL_BUTTON_LEFT) {
        if (drag_) drag_->end(DragScroll::Clock::now());
        release({event.button.x, event.button.y}, false);
      }
      return true;
    case SDL_EVENT_MOUSE_WHEEL:
      wheel({event.wheel.mouse_x, event.wheel.mouse_y}, travelOf(event.wheel));
      return true;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
      pointerLeft();
      return true;
    default:
      return false;
  }
}

void PointerInput::hover(const Target &target, SkPoint point) {
  using enum ViewEvents::Offset;
  const auto path = pathTo(target.view);
  for (auto left = hovered_.rbegin(); left != hovered_.rend(); ++left) {
    if (std::ranges::find(path, *left) != path.end()) continue;
    const auto *view = findView_(*left);
    if (view == nullptr || !listensTo(*view, PointerLeave, PointerLeaveCapture)) continue;
    if (const auto emitter = emitterOf(*view)) emitter->onPointerLeave(pointerEvent(*view, point, {}, pressed_ != 0));
  }
  for (const auto tag : path) {
    if (std::ranges::find(hovered_, tag) != hovered_.end()) continue;
    const auto *view = findView_(tag);
    if (view == nullptr || !listensTo(*view, PointerEnter, PointerEnterCapture)) continue;
    if (const auto emitter = emitterOf(*view)) emitter->onPointerEnter(pointerEvent(*view, point, {}, pressed_ != 0));
  }
  hovered_ = path;
}

void PointerInput::moveTo(SkPoint point) {
  position_ = point;
  if (drag_ && drag_->move(point, DragScroll::Clock::now())) {
    if (pressed_ != 0) release(point, true);
    return;
  }
  const auto target = targetAt(point);
  hover(target, point);
  if (pressed_ != 0) {
    if (const auto *view = findView_(pressed_)) {
      if (const auto emitter = emitterOf(*view)) emitter->onTouchMove(touchEvent(*view, point, target.local, false));
    }
    return;
  }
  for (const auto *view = target.view; view != nullptr; view = view->parent()) {
    if (!listensTo(*view, ViewEvents::Offset::PointerMove, ViewEvents::Offset::PointerMoveCapture)) continue;
    if (const auto emitter = emitterOf(*target.view)) {
      emitter->onPointerMove(pointerEvent(*target.view, point, target.local, false));
    }
    return;
  }
}

void PointerInput::press(SkPoint point) {
  position_ = point;
  if (drag_) drag_->begin(point, DragScroll::Clock::now());
  const auto target = targetAt(point);
  hover(target, point);
  if (target.view == nullptr) return;
  pressed_ = target.view->tag();
  if (const auto emitter = emitterOf(*target.view)) {
    emitter->onTouchStart(touchEvent(*target.view, point, target.local, false));
  }
}

void PointerInput::release(SkPoint point, bool cancelled) {
  position_ = point;
  const auto tag = std::exchange(pressed_, 0);
  const auto *view = tag != 0 ? findView_(tag) : nullptr;
  if (view == nullptr) return;
  const auto emitter = emitterOf(*view);
  if (!emitter) return;
  const auto event = touchEvent(*view, point, targetAt(point).local, true);
  if (cancelled) {
    emitter->onTouchCancel(event);
  } else {
    emitter->onTouchEnd(event);
  }
}

void PointerInput::wheel(SkPoint point, WheelTravel travel) {
  position_ = point;
  travel.distance = wheel_.follow(travel.distance, WheelScroll::Clock::now());
  if (auto *held = wheel_.view() != 0 ? findView_(wheel_.view()) : nullptr) {
    scroll(*held, travel);
  } else if (const auto *scrolled = scrollAt(point, travel)) {
    wheel_.hold(scrolled->tag());
  } else {
    return;
  }
  if (travel.isNotched) {
    hoverOnceStill();
  } else {
    hover(targetAt(point), point);
  }
}

void PointerInput::hoverOnceStill() {
  forgetGlide();
  glideTimer_ = MainLoop::get().addTimer(kGlide, [this] {
    glideTimer_ = 0;
    hover(targetAt(position_), position_);
  });
}

void PointerInput::forgetGlide() {
  if (glideTimer_ == 0) return;
  MainLoop::get().removeTimer(glideTimer_);
  glideTimer_ = 0;
}

const ComponentView *PointerInput::scrollAt(SkPoint point, const WheelTravel &travel) const {
  for (auto *view = targetAt(point).view; view != nullptr; view = view->parent()) {
    if (scroll(*view, travel)) return view;
  }
  return nullptr;
}

void PointerInput::pointerLeft() {
  forgetGlide();
  if (drag_) drag_->cancel();
  if (pressed_ != 0) release(position_, true);
  hover({}, position_);
}

} // namespace rnwebos
