#include "AppUpdates.h"

#include "../logging/Log.h"
#include "../network/HttpGet.h"
#include "../network/NetworkError.h"
#include "Minisign.h"
#include "UpdateError.h"
#include "UpdateFeed.h"

#include <chrono>
#include <condition_variable>
#include <format>
#include <mutex>
#include <string_view>
#include <utility>

namespace rnwebos {

namespace {

using namespace std::chrono_literals;

#if defined(__APPLE__)
constexpr const char *kPlatform = "darwin-aarch64";
#else
constexpr const char *kPlatform = "windows-x86_64";
#endif

// The app's own start has the network and the processor first.
constexpr auto kFirstLook = 10s;
constexpr auto kBetweenLooks = 6h;
constexpr auto kAfterNetworkFailure = 30min;

/// The version a signature's comment names, as Tauri's signer writes it, or empty.
std::string_view versionIn(std::string_view comment) {
  constexpr std::string_view kVersion = "\tversion:";
  const auto start = comment.find(kVersion);
  if (start == std::string_view::npos) return {};
  comment.remove_prefix(start + kVersion.size());
  return comment.substr(0, comment.find('\t'));
}

} // namespace

std::optional<SemanticVersion> fetchUpdate(
    const UpdateSource &source, const UpdateStore &store, const std::stop_token &stop) {
  const auto offered = readUpdateFeed(httpGet(source.feed, stop), kPlatform);
  if (offered.version <= source.installed) return std::nullopt;
  if (const auto waiting = store.waiting(); waiting && offered.version <= *waiting) return std::nullopt;
  const auto file = store.beginDownload(offered.version);
  httpGetFile(offered.url, file, stop);
  const auto comment = checkSignature(file, offered.signature, source.publicKey);
  // Else whoever holds the feed could pass off an old release, signed as it is, for a new one.
  if (const auto named = versionIn(comment); !named.empty() && SemanticVersion::parse(named) != offered.version) {
    throw UpdateError(std::format("the feed offers {}, and the file is {}", offered.version.text(), named));
  }
  store.keep(offered.version);
  return offered.version;
}

AppUpdates::AppUpdates(UpdateSource source, std::filesystem::path directory, StartInstaller startInstaller)
    : source_(std::move(source)), store_(std::move(directory)), startInstaller_(std::move(startInstaller)) {
  store_.forgetUpTo(source_.installed);
}

bool AppUpdates::installAtStart() const {
  const auto version = store_.waiting();
  if (!version || !store_.isFirstTry(*version)) return false;
  log(LogLevel::Info, std::format("Installing version {}", version->text()));
  return startInstaller_(store_.installerOf(*version), AfterInstall::StartApp);
}

void AppUpdates::watch() {
  thread_ = std::jthread([this](const std::stop_token &stop) { run(stop); });
}

void AppUpdates::run(const std::stop_token &stop) const {
  std::mutex mutex;
  std::condition_variable wake;
  const std::stop_callback onStop(stop, [&mutex, &wake] {
    { const std::scoped_lock heard(mutex); }
    wake.notify_one();
  });
  std::unique_lock lock(mutex);
  std::chrono::seconds pause = kFirstLook;
  while (true) {
    if (wake.wait_for(lock, pause, [&stop] { return stop.stop_requested(); })) return;
    pause = look(stop);
  }
}

std::chrono::seconds AppUpdates::look(const std::stop_token &stop) const {
  const auto giveUp = [this, &stop](const char *why) {
    if (!stop.stop_requested()) log(LogLevel::Warning, std::format("No update: {}", why));
    store_.forgetUpTo(source_.installed);
  };
  try {
    const auto version = fetchUpdate(source_, store_, stop);
    if (version) log(LogLevel::Info, std::format("Version {} will be installed when the app closes", version->text()));
  } catch (const NetworkError &error) {
    giveUp(error.what());
    return kAfterNetworkFailure;
  } catch (const UpdateError &error) {
    giveUp(error.what());
  } catch (const std::filesystem::filesystem_error &error) {
    giveUp(error.what());
  }
  return kBetweenLooks;
}

void AppUpdates::finish(bool install) {
  if (thread_.joinable()) {
    thread_.request_stop();
    thread_.join();
  }
  const auto version = store_.waiting();
  if (!install || !version) return;
  log(LogLevel::Info, std::format("Installing version {}", version->text()));
  startInstaller_(store_.installerOf(*version), AfterInstall::Nothing);
}

} // namespace rnwebos
