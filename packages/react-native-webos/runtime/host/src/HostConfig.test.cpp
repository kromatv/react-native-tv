#include "HostConfig.h"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;

struct ResourceDirectory {
  ResourceDirectory() {
    fs::remove_all(path);
    fs::create_directories(path);
  }
  ~ResourceDirectory() {
    fs::remove_all(path);
  }
  ResourceDirectory(const ResourceDirectory &) = delete;
  ResourceDirectory &operator=(const ResourceDirectory &) = delete;

  HostConfig load(const std::string &json) const {
    std::ofstream(path / "react-native-webos.json") << json;
    return loadHostConfig(path.string());
  }

  const fs::path path{fs::temp_directory_path() / "rn-webos-host-config-test"};
};

} // namespace

TEST_CASE_FIXTURE(ResourceDirectory, "loadHostConfig reads every field") {
  const auto config = load(R"({
    "appKey": "main", "packageId": "org.example.tv", "bundleFile": "index.bundle",
    "bundleUrl": "http://10.0.0.2:8081/index.bundle",
    "log": {"host": "10.0.0.2", "port": 9100}, "development": true
  })");

  CHECK(config.appKey == "main");
  CHECK(config.packageId == "org.example.tv");
  CHECK(config.bundleFile == "index.bundle");
  CHECK(config.bundleUrl == "http://10.0.0.2:8081/index.bundle");
  REQUIRE(config.logEndpoint.has_value());
  CHECK(config.logEndpoint->host == "10.0.0.2");
  CHECK(config.logEndpoint->port == 9100);
  CHECK(config.development);
  CHECK(config.resourceDir == path.string());
}

TEST_CASE_FIXTURE(ResourceDirectory, "loadHostConfig defaults every optional field") {
  const auto config = load(
      R"({"appKey": "main", "bundleFile": "index.bundle", "bundleUrl": null, "log": null, "development": null})");
  const auto bare = load(R"({"appKey": "main", "bundleFile": "index.bundle"})");

  CHECK_FALSE(config.bundleUrl.has_value());
  CHECK_FALSE(config.logEndpoint.has_value());
  CHECK_FALSE(config.development);
  CHECK(bare.packageId.empty());
  CHECK_FALSE(bare.bundleUrl.has_value());
  CHECK_FALSE(bare.logEndpoint.has_value());
  CHECK_FALSE(bare.development);
}

TEST_CASE_FIXTURE(ResourceDirectory, "loadHostConfig reads the window of an app on a computer, which a TV's has none of") {
  const std::string required = R"("appKey": "main", "bundleFile": "index.bundle")";

  const auto config = load(
      "{" + required + R"(, "window": {"title": "Demo", "width": 1280, "height": 800, "minWidth": 960, "minHeight": 600}})");

  REQUIRE(config.window.has_value());
  CHECK(config.window->title == "Demo");
  CHECK(config.window->size == PixelSize{.width = 1280, .height = 800});
  CHECK(config.window->minimum == PixelSize{.width = 960, .height = 600});
  CHECK_FALSE(load("{" + required + "}").window.has_value());
  CHECK_THROWS_WITH(
      load("{" + required + R"(, "window": {"title": "Demo", "width": "wide"}})"),
      "react-native-webos.json: `window.width` must be a number of points");
  CHECK_THROWS_AS(load("{" + required + R"(, "window": 1280})"), HostConfigError);
}

TEST_CASE_FIXTURE(ResourceDirectory, "loadHostConfig reads the installer an app draws itself, which most have none of") {
  const std::string required = R"("appKey": "main", "bundleFile": "index.bundle")";

  const auto config = load("{" + required + R"(, "installer": {"appKey": "setup", "width": 880, "height": 560}})");

  REQUIRE(config.installer.has_value());
  CHECK(config.installer->appKey == "setup");
  CHECK(config.installer->size == PixelSize{.width = 880, .height = 560});
  CHECK_FALSE(load("{" + required + "}").installer.has_value());
  CHECK_THROWS_WITH_AS(
      load("{" + required + R"(, "installer": {"appKey": "setup", "width": 880}})"),
      "react-native-webos.json: `installer.height` must be a number of points",
      HostConfigError);
  CHECK_THROWS_AS(load("{" + required + R"(, "installer": "setup"})"), HostConfigError);
}

TEST_CASE_FIXTURE(ResourceDirectory, "loadHostConfig reads where an app on a computer finds its updates") {
  const std::string required = R"("appKey": "main", "bundleFile": "index.bundle")";

  const auto config = load(
      "{" + required + R"(, "updates": {"feed": "https://example.com/latest.json", "publicKey": "RWR", "version": "1.2.3"}})");

  REQUIRE(config.updates.has_value());
  CHECK(config.updates->feed == "https://example.com/latest.json");
  CHECK(config.updates->publicKey == "RWR");
  CHECK(config.updates->version == "1.2.3");
  CHECK_FALSE(load("{" + required + "}").updates.has_value());
  CHECK_THROWS_WITH(
      load("{" + required + R"(, "updates": {"feed": "https://example.com/latest.json"}})"),
      "react-native-webos.json: `publicKey` must be a non-empty string");
  CHECK_THROWS_AS(load("{" + required + R"(, "updates": true})"), HostConfigError);
}

TEST_CASE_FIXTURE(ResourceDirectory, "loadHostConfig ignores a field it does not know") {
  const auto config = load(R"({"appKey": "main", "bundleFile": "index.bundle", "resolution": "4k", "voice": {}})");

  CHECK(config.appKey == "main");
}

TEST_CASE_FIXTURE(ResourceDirectory, "loadHostConfig names what is wrong") {
  const std::string required = R"("appKey": "main", "bundleFile": "index.bundle")";

  CHECK_THROWS_AS(loadHostConfig((path / "missing").string()), HostConfigError);
  CHECK_THROWS_AS(load("[]"), HostConfigError);
  CHECK_THROWS_AS(load(R"({"appKey": "", "bundleFile": "index.bundle"})"), HostConfigError);
  CHECK_THROWS_AS(load(R"({"bundleFile": "index.bundle"})"), HostConfigError);
  CHECK_THROWS_AS(load(R"({"appKey": "main", "bundleFile": 1})"), HostConfigError);
  CHECK_THROWS_AS(load("{" + required + R"(, "packageId": 7})"), HostConfigError);
  CHECK_THROWS_AS(load("{" + required + R"(, "log": {"host": "10.0.0.2", "port": "9100"}})"), HostConfigError);
  CHECK_THROWS_AS(load("{" + required + R"(, "bundleUrl": 8081})"), HostConfigError);
  CHECK_THROWS_AS(load("{" + required + R"(, "development": "yes"})"), HostConfigError);
  CHECK_THROWS_AS(load("{" + required + R"(, "log": {"host": "10.0.0.2", "port": 0}})"), HostConfigError);
  CHECK_THROWS_AS(load("{" + required + R"(, "log": {"host": "10.0.0.2", "port": 70000}})"), HostConfigError);
  CHECK_THROWS_AS(load("{" + required + R"(, "log": {"host": "", "port": 9100}})"), HostConfigError);
  CHECK_THROWS_AS(load("{" + required + R"(, "log": 9100})"), HostConfigError);
  CHECK_THROWS_AS(load("{" + required + R"(, "padding": ")" + std::string(70 * 1024, 'x') + "\"}"), HostConfigError);
  CHECK_THROWS_WITH(load(R"({"appKey": "main"})"), "react-native-webos.json: `bundleFile` must be a non-empty string");
}

} // namespace rnwebos
