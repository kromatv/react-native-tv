#pragma once

#include "ComponentView.h"

#include <react/renderer/components/modal/ModalHostViewShadowNode.h>

#include <memory>

namespace rnwebos {

/// A `<Modal>`: drawn above every other view at the screen's origin, across
/// the logical screen, whatever its place in the tree. Emits `onShow` once
/// laid out. While mounted it takes Back from `BackHandler`, as a Modal's
/// dialog does on Android: the Modal mounted last gets `onRequestClose`.
class ModalHostView final : public ComponentView {
 public:
  using ComponentView::ComponentView;
  ~ModalHostView() override;

  void updateState(const facebook::react::State::Shared &state) override;
  void updateLayout(const facebook::react::LayoutMetrics &layoutMetrics) override;

  /// Sends `onRequestClose` to the Modal mounted last in `scene`. Returns
  /// false when no Modal is mounted there, so Back goes to `BackHandler`.
  static bool requestCloseTopmost(const Scene &scene);

  /// Lays every mounted Modal out again across the current logical screen.
  static void followScreen();

  bool blocksPointer() const override;

 protected:
  bool isOverlay() const override;
  void didMount() override;
  void willUnmount() override;

 private:
  void leaveStack();

  std::shared_ptr<const facebook::react::ModalHostViewShadowNode::ConcreteState> state_;
  bool shown_{false};
};

} // namespace rnwebos
