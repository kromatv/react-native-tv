#include "AppearanceModule.h"

#include "../platform/HostWindow.h"
#include "../platform/MainLoop.h"
#include "PlatformModuleRegistry.h"

namespace rnwebos {

AppearanceModule::AppearanceModule(std::shared_ptr<facebook::react::CallInvoker> jsInvoker, const ModuleContext &)
    : NativeAppearanceCxxSpec(std::move(jsInvoker)) {}

facebook::jsi::String AppearanceModule::getColorScheme(facebook::jsi::Runtime &runtime) {
  return facebook::jsi::String::createFromUtf8(runtime, colorScheme_);
}

void AppearanceModule::setColorScheme(facebook::jsi::Runtime &runtime, facebook::jsi::String colorScheme) {
  const bool isLight = colorScheme.utf8(runtime) == "light";
  colorScheme_ = isLight ? "light" : "dark";
  MainLoop::get().post([scheme = isLight ? ColorScheme::Light : ColorScheme::Dark] {
    if (auto *window = HostWindow::current()) window->setColorScheme(scheme);
  });
}

void AppearanceModule::addListener(facebook::jsi::Runtime &, facebook::jsi::String) {}

void AppearanceModule::removeListeners(facebook::jsi::Runtime &, double) {}

RN_WEBOS_PLATFORM_MODULE("Appearance", AppearanceModule);

} // namespace rnwebos
