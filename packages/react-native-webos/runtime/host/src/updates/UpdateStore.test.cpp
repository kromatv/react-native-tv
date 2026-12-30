#include "TestDirectory.test.h"
#include "UpdateStore.h"

#include <doctest/doctest.h>

namespace rnwebos {

namespace {

namespace fs = std::filesystem;

struct StoreInDirectory : testing::TestDirectory {
  void hold(std::string_view text) const {
    std::ofstream(store.beginDownload(version(text))) << text;
    store.keep(version(text));
  }

  static SemanticVersion version(std::string_view text) { return SemanticVersion::parse(text).value(); }

  const fs::path directory{path / "updates"};
  const UpdateStore store{directory};
};

} // namespace

TEST_CASE_FIXTURE(StoreInDirectory, "UpdateStore holds the last update it was given") {
  CHECK_FALSE(store.waiting().has_value());

  hold("1.3.0-beta.2");
  hold("1.3.0");

  CHECK(store.waiting() == version("1.3.0"));
  CHECK(read(store.installerOf(version("1.3.0"))) == "1.3.0");
  CHECK(std::distance(fs::directory_iterator(directory), {}) == 1);
}

TEST_CASE_FIXTURE(StoreInDirectory, "UpdateStore does not offer an update that is still downloaded") {
  std::ofstream(store.beginDownload(version("1.3.0"))) << "half";

  CHECK_FALSE(store.waiting().has_value());
}

TEST_CASE_FIXTURE(StoreInDirectory, "UpdateStore forgets an update once it is installed, and what is not one") {
  hold("1.3.0");
  write("updates/1.4.0.part", "half");
  write("updates/readme.txt", "");

  store.forgetUpTo(version("1.2.0"));
  CHECK(store.waiting() == version("1.3.0"));
  CHECK(std::distance(fs::directory_iterator(directory), {}) == 1);

  store.forgetUpTo(version("1.3.0"));
  CHECK(fs::is_empty(directory));
}

TEST_CASE_FIXTURE(StoreInDirectory, "UpdateStore tells the first try of a version from the next") {
  hold("1.3.0");

  CHECK(store.isFirstTry(version("1.3.0")));
  CHECK_FALSE(UpdateStore(directory).isFirstTry(version("1.3.0")));

  hold("1.3.1");
  CHECK(store.isFirstTry(version("1.3.1")));
  CHECK_FALSE(UpdateStore(path / "missing").isFirstTry(version("1.3.0")));
}

} // namespace rnwebos
