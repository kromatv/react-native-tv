#include "BundleLoader.h"

#include "../network/FileUri.h"
#include "../network/HttpGet.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace rnwebos {

Bundle loadBundleFile(const std::string &path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) throw BundleError("No bundle at " + path);
  std::ostringstream contents;
  contents << file.rdbuf();
  return Bundle{
      .script = std::make_unique<facebook::react::JSBigStdString>(contents.str()),
      .sourceURL = fileUri(path),
  };
}

Bundle downloadBundle(const std::string &url) {
  return Bundle{.script = std::make_unique<facebook::react::JSBigStdString>(httpGet(url)), .sourceURL = url};
}

} // namespace rnwebos
