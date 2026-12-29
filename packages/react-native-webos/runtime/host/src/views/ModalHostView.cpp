#include "ModalHostView.h"

#include "../mounting/ComponentViewRegistry.h"
#include "../mounting/LogicalScreen.h"

#include <react/renderer/components/FBReactNativeSpec/EventEmitters.h>

#include <algorithm>
#include <vector>

namespace rnwebos {

namespace {

std::vector<ModalHostView *> &mountedModals() {
  static std::vector<ModalHostView *> modals;
  return modals;
}

const facebook::react::ModalHostViewEventEmitter *modalEvents(const ComponentView &view) {
  const auto &emitter = view.eventEmitter();
  return emitter ? &static_cast<const facebook::react::ModalHostViewEventEmitter &>(*emitter) : nullptr;
}

} // namespace

ModalHostView::~ModalHostView() {
  leaveStack();
}

void ModalHostView::updateState(const facebook::react::State::Shared &state) {
  state_ = std::static_pointer_cast<const facebook::react::ModalHostViewShadowNode::ConcreteState>(state);
}

void ModalHostView::updateLayout(const facebook::react::LayoutMetrics &layoutMetrics) {
  ComponentView::updateLayout(layoutMetrics);
  const auto *events = modalEvents(*this);
  if (shown_ || layoutMetrics.frame.size.width <= 0 || events == nullptr) return;
  shown_ = true;
  events->onShow({});
}

bool ModalHostView::requestCloseTopmost(const Scene &scene) {
  const auto &modals = mountedModals();
  const auto topmost =
      std::find_if(modals.rbegin(), modals.rend(), [&scene](auto *modal) { return &modal->scene() == &scene; });
  if (topmost == modals.rend()) return false;
  if (const auto *events = modalEvents(**topmost)) events->onRequestClose({});
  return true;
}

void ModalHostView::followScreen() {
  for (const auto *modal : mountedModals()) {
    if (modal->state_ != nullptr) modal->state_->updateState(facebook::react::ModalHostViewState(currentLogicalScreen()));
  }
}

bool ModalHostView::blocksPointer() const {
  return true;
}

bool ModalHostView::isOverlay() const {
  return true;
}

void ModalHostView::didMount() {
  leaveStack();
  mountedModals().push_back(this);
}

void ModalHostView::willUnmount() {
  leaveStack();
}

void ModalHostView::leaveStack() {
  auto &modals = mountedModals();
  std::erase(modals, this);
}

RN_WEBOS_COMPONENT_VIEW("ModalHostView", ModalHostView);

} // namespace rnwebos
