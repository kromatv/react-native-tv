#pragma once

#include "../platform/MainLoop.h"
#include "../render/Scene.h"
#include "DragScroll.h"
#include "WheelScroll.h"
#include "WheelTravel.h"

#include <react/renderer/core/ReactPrimitives.h>
#include <react/renderer/graphics/Point.h>

#include <SDL3/SDL_events.h>

#include <functional>
#include <memory>
#include <vector>

namespace rnwebos {

class ComponentView;

/// The remote's pointer (LG's Magic Remote), which reaches the app as a mouse
/// (docs/reference/webos-window-input.md, section 9). Moving it sends W3C
/// pointer enter, leave and move events to the views under it, which is what
/// `Pressable`'s hover callbacks read; its button sends touches, which React
/// Native's responder system turns into presses; its wheel scrolls the nearest
/// view that scrolls. Main thread only.
class PointerInput final {
 public:
  using ViewFinder = std::function<ComponentView *(facebook::react::Tag tag)>;

  /// `findView` resolves a mounted view, or null once it is gone.
  PointerInput(Scene &scene, ViewFinder findView);
  ~PointerInput();

  PointerInput(const PointerInput &) = delete;
  PointerInput &operator=(const PointerInput &) = delete;

  /// The pointer is also a finger on a touch screen: dragging it scrolls.
  void scrollByDragging();

  /// Whether something at `point` of the window answers a press.
  bool isPressable(SkPoint point) const;

  /// Takes a mouse event of the window; true when it was one.
  bool handleEvent(const SDL_Event &event);

  /// The pointer is gone: the remote went back to its arrow keys, or the app
  /// lost the focus. Ends the hover and cancels a press in progress.
  void pointerLeft();

 private:
  struct Target {
    ComponentView *view{nullptr};
    SkPoint local{};
  };

  Target targetAt(SkPoint point) const;
  void moveTo(SkPoint point);
  void press(SkPoint point);
  void release(SkPoint point, bool cancelled);
  void wheel(SkPoint point, WheelTravel travel);
  /// Scrolls the nearest view at `point` that has room to, which it returns, or null.
  const ComponentView *scrollAt(SkPoint point, const WheelTravel &travel) const;
  void hover(const Target &target, SkPoint point);
  /// Hovers what is under the pointer, which did not move, once the content that glides did.
  void hoverOnceStill();
  void forgetGlide();

  Scene &scene_;
  const ViewFinder findView_;
  std::vector<facebook::react::Tag> hovered_;
  facebook::react::Tag pressed_{0};
  SkPoint position_{};
  std::unique_ptr<DragScroll> drag_;
  WheelScroll wheel_;
  MainLoop::Id glideTimer_{0};
};

} // namespace rnwebos
