#include "AppInstallerModule.h"

#include "../modules/PlatformModuleRegistry.h"
#include "../platform/MainLoop.h"
#include "InstallerRun.h"

#include <react/bridging/Bridging.h>

#include <string_view>
#include <utility>

namespace rnwebos {

namespace {

namespace jsi = facebook::jsi;

std::string nameOf(InstallOutcome outcome) {
  switch (outcome) {
    case InstallOutcome::Installed:
      return "installed";
    case InstallOutcome::AddedToSteam:
      return "addedToSteam";
    case InstallOutcome::MissingInSteam:
      return "missingInSteam";
    case InstallOutcome::Refused:
      return "refused";
    default:
      return "failed";
  }
}

InstallerAnswer answerNamed(std::string_view name) {
  if (name == "open") return InstallerAnswer::Open;
  return name == "openOnce" ? InstallerAnswer::OpenOnce : InstallerAnswer::Close;
}

AppInstallerModule &moduleOf(facebook::react::TurboModule &module) {
  return static_cast<AppInstallerModule &>(module);
}

} // namespace

AppInstallerModule::AppInstallerModule(std::shared_ptr<facebook::react::CallInvoker> jsInvoker, const ModuleContext &)
    : TurboModule("AppInstaller", std::move(jsInvoker)) {
  methodMap_["getConstants"] = {
      .argCount = 0,
      .invoker = [](jsi::Runtime &runtime, TurboModule &module, const jsi::Value *, std::size_t) -> jsi::Value {
        return moduleOf(module).getConstants(runtime);
      }};
  methodMap_["install"] = {
      .argCount = 0,
      .invoker = [](jsi::Runtime &runtime, TurboModule &module, const jsi::Value *, std::size_t) -> jsi::Value {
        auto &installer = moduleOf(module);
        return facebook::react::bridging::toJs(runtime, installer.install(runtime), installer.jsInvoker_);
      }};
  methodMap_["finish"] = {
      .argCount = 1,
      .invoker = [](jsi::Runtime &runtime, TurboModule &module, const jsi::Value *arguments, std::size_t count) -> jsi::Value {
        moduleOf(module).finish(count > 0 ? arguments[0].asString(runtime).utf8(runtime) : std::string());
        return jsi::Value::undefined();
      }};
}

jsi::Object AppInstallerModule::getConstants(jsi::Runtime &runtime) const {
  jsi::Object constants(runtime);
  constants.setProperty(runtime, "isInstaller", InstallerRun::current() != nullptr);
  constants.setProperty(runtime, "canOpenOnce", canOpenOnce());
  return constants;
}

facebook::react::AsyncPromise<std::string> AppInstallerModule::install(jsi::Runtime &runtime) {
  facebook::react::AsyncPromise<std::string> promise(runtime, jsInvoker_);
  const auto *run = InstallerRun::current();
  if (run == nullptr) {
    promise.resolve(nameOf(InstallOutcome::Failed));
    return promise;
  }
  worker_ = std::jthread([promise, program = run->program()]() mutable {
    promise.resolve(nameOf(rnwebos::install(program)));
  });
  return promise;
}

void AppInstallerModule::finish(const std::string &answer) const {
  MainLoop::get().post([chosen = answerNamed(answer)] {
    if (auto *run = InstallerRun::current()) run->answer(chosen);
  });
}

RN_WEBOS_PLATFORM_MODULE("AppInstaller", AppInstallerModule);

} // namespace rnwebos
