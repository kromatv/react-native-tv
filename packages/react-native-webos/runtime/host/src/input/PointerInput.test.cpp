#include "PointerInput.h"

#include "../threading/MainLoop.test.h"
#include "../views/ViewTesting.test.h"

#include <doctest/doctest.h>

#include <chrono>
#include <optional>

namespace rnwebos {

namespace {

using testing::frameAt;
using testing::place;
using testing::viewProps;

class ScrollingView final : public ComponentView {
 public:
  using ComponentView::ComponentView;

  bool scrollByWheel(facebook::react::Point delta) override {
    scrolled = delta;
    return takesWheel;
  }

  bool glideByWheel(facebook::react::Point delta) override {
    glides = true;
    return scrollByWheel(delta);
  }

  std::optional<facebook::react::Point> scrolled;
  bool takesWheel{true};
  bool glides{false};
};

class CoveringLayer final : public SceneLayer {
 public:
  void draw(SkCanvas &) override {}
  bool blocksPointer() const override {
    return true;
  }
};

class WatchedLayer final : public SceneLayer {
 public:
  void draw(SkCanvas &) override {}
  ComponentView *viewAt(SkPoint, SkPoint *) override {
    ++looks;
    return nullptr;
  }

  int looks{0};
};

facebook::react::Props::Shared plain() {
  return viewProps([](facebook::react::ViewProps &) {});
}

/// A root over the screen, a scrolling list at (50, 50) and a row inside it.
struct Tree {
  Scene scene{PixelSize{.width = 400, .height = 300}};
  ComponentView root{scene, 1};
  ScrollingView list{scene, 2};
  ComponentView row{scene, 3};
  PointerInput pointer{scene, [this](facebook::react::Tag tag) -> ComponentView * {
                         if (tag == 1) return &root;
                         if (tag == 2) return &list;
                         return tag == 3 ? &row : nullptr;
                       }};

  Tree() {
    place(root, plain(), frameAt(0, 0, 400, 300));
    place(list, plain(), frameAt(50, 50, 200, 200));
    place(row, plain(), frameAt(0, 0, 200, 40));
    root.mountAsRoot(Scene::kSurfaceOrder);
    root.mountChild(list, 0);
    list.mountChild(row, 0);
  }

  SDL_Event wheelAt(float x, float y, float notches) const {
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_WHEEL;
    event.wheel.y = notches;
    event.wheel.mouse_x = x;
    event.wheel.mouse_y = y;
    return event;
  }
};

} // namespace

TEST_CASE_FIXTURE(Tree, "the scene finds the view under the pointer, top layer first") {
  SkPoint local{};

  CHECK(scene.viewAt({60, 60}, &local) == &row);
  CHECK(local == SkPoint{10, 10});
  CHECK(scene.viewAt({10, 10}, &local) == &root);

  CoveringLayer dialog;
  scene.addLayer(dialog, Scene::kDialogOrder);
  CHECK(scene.viewAt({60, 60}, &local) == nullptr);
  scene.removeLayer(dialog);
  CHECK(scene.viewAt({60, 60}, &local) == &row);
}

TEST_CASE_FIXTURE(Tree, "the wheel scrolls the nearest view that takes it, down for a notch towards the user") {
  CHECK(pointer.handleEvent(wheelAt(60, 60, -1)));

  REQUIRE(list.scrolled.has_value());
  CHECK(list.scrolled->x == doctest::Approx(0));
  CHECK(list.scrolled->y == doctest::Approx(100));
}

TEST_CASE_FIXTURE(Tree, "a scroll stays on the view it began on, though the pointer is over another by now") {
  pointer.handleEvent(wheelAt(60, 60, -1));
  list.scrolled.reset();

  pointer.handleEvent(wheelAt(10, 10, -1));

  CHECK(list.scrolled.has_value());
}

TEST_CASE_FIXTURE(Tree, "a whole notch glides, and a part of one is followed as it comes") {
  pointer.handleEvent(wheelAt(60, 60, -0.2F));
  CHECK(list.scrolled->y == doctest::Approx(20));
  CHECK_FALSE(list.glides);

  pointer.handleEvent(wheelAt(60, 60, -2));
  CHECK(list.scrolled->y == doctest::Approx(200));
  CHECK(list.glides);
}

TEST_CASE_FIXTURE(Tree, "the pointer finds what came under it once a glide is over, unless it left") {
  const testing::MainLoopScope loop;
  WatchedLayer watched;
  scene.addLayer(watched, Scene::kDialogOrder);

  pointer.handleEvent(wheelAt(60, 60, -1));
  const int looksDuring = watched.looks;
  loop.runFor(std::chrono::milliseconds(330));
  CHECK(watched.looks == looksDuring + 1);

  pointer.handleEvent(wheelAt(60, 60, -1));
  pointer.pointerLeft();
  const int looksOnceGone = watched.looks;
  loop.runFor(std::chrono::milliseconds(330));
  CHECK(watched.looks == looksOnceGone);
  scene.removeLayer(watched);
}

TEST_CASE_FIXTURE(Tree, "a wheel turned over no scrolling view scrolls nothing") {
  CHECK(pointer.handleEvent(wheelAt(10, 10, -1)));

  CHECK(!list.scrolled.has_value());
}

TEST_CASE_FIXTURE(Tree, "a pointer over views with no event emitter moves, presses and leaves without an event") {
  SDL_Event motion{};
  motion.type = SDL_EVENT_MOUSE_MOTION;
  motion.motion.x = 60;
  motion.motion.y = 60;
  SDL_Event down{};
  down.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
  down.button.button = SDL_BUTTON_LEFT;
  down.button.x = 60;
  down.button.y = 60;
  SDL_Event up = down;
  up.type = SDL_EVENT_MOUSE_BUTTON_UP;

  CHECK(pointer.handleEvent(motion));
  CHECK(pointer.handleEvent(down));
  CHECK(pointer.handleEvent(up));
  pointer.pointerLeft();
}

TEST_CASE_FIXTURE(Tree, "a finger that slides over a list scrolls it, and presses nothing any more") {
  SDL_Event down{};
  down.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
  down.button.button = SDL_BUTTON_LEFT;
  down.button.x = 60;
  down.button.y = 90;
  SDL_Event motion{};
  motion.type = SDL_EVENT_MOUSE_MOTION;
  motion.motion.x = 60;
  motion.motion.y = 60;
  SDL_Event up = down;
  up.type = SDL_EVENT_MOUSE_BUTTON_UP;

  pointer.handleEvent(down);
  pointer.handleEvent(motion);
  CHECK(!list.scrolled.has_value());

  pointer.scrollByDragging();
  pointer.handleEvent(down);
  pointer.handleEvent(motion);

  REQUIRE(list.scrolled.has_value());
  CHECK(list.scrolled->y == doctest::Approx(30));
  CHECK(pointer.handleEvent(up));
  pointer.pointerLeft();
}

TEST_CASE_FIXTURE(Tree, "what answers a press is pressable, and so is what it holds") {
  CHECK_FALSE(pointer.isPressable({60, 60}));

  place(list, viewProps([](facebook::react::ViewProps &props) {
          props.events[facebook::react::ViewEvents::Offset::Click] = true;
        }),
        frameAt(50, 50, 200, 200));

  CHECK(pointer.isPressable({60, 60}));
  CHECK_FALSE(pointer.isPressable({10, 10}));
}

TEST_CASE_FIXTURE(Tree, "an event that is not the pointer's is left to the host") {
  SDL_Event key{};
  key.type = SDL_EVENT_KEY_DOWN;

  CHECK(!pointer.handleEvent(key));
}

} // namespace rnwebos
