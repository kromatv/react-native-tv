#include "../network/Base64.h"
#include "../network/LoopbackServer.test.h"
#include "../network/NetworkError.h"
#include "AppUpdates.h"
#include "SignedInstaller.test.h"
#include "TestDirectory.test.h"
#include "UpdateError.h"

#include <doctest/doctest.h>

#include <chrono>
#include <format>
#include <string>
#include <thread>
#include <vector>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;
using namespace std::chrono_literals;
using namespace testing;

SemanticVersion version(std::string_view text) { return SemanticVersion::parse(text).value(); }

struct Offer {
  std::string version{"1.3.0"};
  std::string installer{kInstaller};
  std::string signature{kSignature};
};

/// An address that offers one release: a feed, then the installer the feed names.
struct Release : TestDirectory {
  void offer(const Offer &offer) {
    const auto feed = std::format(
        R"({{"version": "{}", "platforms": {{"windows-x86_64": {{"url": "{}", "signature": "{}"}}}}}})", offer.version,
        server.url("http", "/setup.exe"), encodeBase64(offer.signature));
    peer = std::jthread([this, answers = std::vector{feed, offer.installer}] {
      for (const auto &body : answers) {
        const int socket = server.accept(500ms);
        if (socket < 0) return;
        ++requests;
        readUntil(socket, "\r\n\r\n");
        writeAll(socket, std::format("HTTP/1.1 200 OK\r\nConnection: close\r\nContent-Length: {}\r\n\r\n{}", body.size(), body));
        ::close(socket);
      }
    });
  }

  void hangUp() {
    peer = std::jthread([this] {
      if (const int socket = server.accept(500ms); socket >= 0) ::close(socket);
    });
  }

  UpdateSource source(std::string_view installed) const {
    return {.feed = server.url("http", "/latest.json"), .publicKey = kPublicKey, .installed = version(installed)};
  }

  std::optional<SemanticVersion> fetch(std::string_view installed) {
    auto fetched = fetchUpdate(source(installed), store, {});
    peer.join();
    return fetched;
  }

  LoopbackServer server;
  UpdateStore store{path / "updates"};
  int requests{0};
  std::jthread peer;
};

struct StartedInstaller {
  fs::path installer;
  AfterInstall after{AfterInstall::Nothing};
};

struct Installed : Release {
  AppUpdates updates(std::string_view installed) {
    return {source(installed), path / "updates", [this](const fs::path &installer, AfterInstall after) {
              started.push_back({.installer = installer, .after = after});
              return true;
            }};
  }

  void hold(std::string_view text) const {
    std::ofstream(store.beginDownload(version(text))) << text;
    store.keep(version(text));
  }

  std::vector<StartedInstaller> started;
};

} // namespace

TEST_CASE_FIXTURE(Release, "fetchUpdate downloads a newer release, which then waits") {
  offer({});

  CHECK(fetch("1.2.0") == version("1.3.0"));

  CHECK(store.waiting() == version("1.3.0"));
  CHECK(read(store.installerOf(version("1.3.0"))) == kInstaller);
}

TEST_CASE_FIXTURE(Release, "fetchUpdate downloads nothing that is not newer than the app and than what waits") {
  offer({});
  CHECK_FALSE(fetch("1.3.0").has_value());

  offer({});
  CHECK(fetch("1.2.0").has_value());
  offer({});
  CHECK_FALSE(fetch("1.2.0").has_value());

  CHECK(requests == 4);
}

TEST_CASE_FIXTURE(Release, "fetchUpdate keeps no installer that is not the one its author signed") {
  offer({.installer = "another program"});

  CHECK_THROWS_WITH_AS(fetch("1.2.0"), "the file is not the one that was signed", UpdateError);

  CHECK_FALSE(store.waiting().has_value());
}

TEST_CASE_FIXTURE(Release, "fetchUpdate refuses an old release offered as a new one") {
  offer({.version = "9.0.0"});

  CHECK_THROWS_WITH_AS(fetch("1.4.0"), "the feed offers 9.0.0, and the file is 1.3.0", UpdateError);

  CHECK_FALSE(store.waiting().has_value());
}

TEST_CASE_FIXTURE(Installed, "AppUpdates installs what waits when the app closes") {
  auto app = updates("1.2.0");
  hold("1.3.0");

  app.finish(true);

  REQUIRE(started.size() == 1);
  CHECK(started.front().installer == store.installerOf(version("1.3.0")));
  CHECK(started.front().after == AfterInstall::Nothing);
}

TEST_CASE_FIXTURE(Installed, "AppUpdates leaves an update for the next start when the computer shuts down, and tries it once") {
  auto closing = updates("1.2.0");
  hold("1.3.0");
  closing.finish(false);
  CHECK(started.empty());

  CHECK(updates("1.2.0").installAtStart());
  CHECK_FALSE(updates("1.2.0").installAtStart());

  REQUIRE(started.size() == 1);
  CHECK(started.front().after == AfterInstall::StartApp);
}

TEST_CASE_FIXTURE(Installed, "AppUpdates has nothing to install once the app is the version that waited") {
  hold("1.3.0");

  auto app = updates("1.3.0");

  CHECK_FALSE(app.installAtStart());
  app.finish(true);
  CHECK(started.empty());
}

TEST_CASE_FIXTURE(Installed, "AppUpdates looks again in some hours, and sooner where the network failed") {
  const auto app = updates("1.2.0");

  offer({});
  const auto afterAnUpdate = app.look({});
  CHECK(store.waiting() == version("1.3.0"));

  offer({.version = "9.0.0"});
  CHECK(app.look({}) == afterAnUpdate);

  hangUp();
  CHECK(app.look({}) < afterAnUpdate);
}

TEST_CASE_FIXTURE(Installed, "AppUpdates goes on where it cannot write what it downloads") {
  const auto app = updates("1.2.0");
  std::ofstream(path / "updates") << "a file where the directory goes";
  offer({});

  CHECK(app.look({}) >= 1h);
}

TEST_CASE_FIXTURE(Installed, "AppUpdates stops looking at once when the app closes") {
  auto app = updates("1.2.0");
  const auto begun = std::chrono::steady_clock::now();

  app.watch();
  app.finish(true);

  CHECK(std::chrono::steady_clock::now() - begun < 5s);
  CHECK(started.empty());
}

} // namespace rnwebos
