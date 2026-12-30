#pragma once

#include "../modules/ModuleContext.h"

#include <ReactCommon/CallInvoker.h>
#include <ReactCommon/TurboModule.h>
#include <react/bridging/Promise.h>

#include <memory>
#include <string>
#include <thread>

namespace rnwebos {

/// `AppInstaller`, what the app's own installer window works with
/// (src/installer/index.ts). `getConstants` says whether there is one.
class AppInstallerModule final : public facebook::react::TurboModule {
 public:
  AppInstallerModule(std::shared_ptr<facebook::react::CallInvoker> jsInvoker, const ModuleContext &context);

  facebook::jsi::Object getConstants(facebook::jsi::Runtime &runtime) const;
  /// Installs the app, and answers with how it went. It never rejects.
  facebook::react::AsyncPromise<std::string> install(facebook::jsi::Runtime &runtime);
  /// Closes the window: `open`, `openOnce` or `close`.
  void finish(const std::string &answer) const;

 private:
  std::jthread worker_;
};

} // namespace rnwebos
