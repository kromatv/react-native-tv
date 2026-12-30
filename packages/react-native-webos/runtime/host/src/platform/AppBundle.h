#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace rnwebos {

/// The `.app` this program runs in on a Mac, or empty.
std::filesystem::path bundleOfProgram();

/// Runs `command`, its program's path first, and waits for it. True when it succeeded.
bool runCommand(std::vector<std::string> command);

/// A directory of its own beside `bundle`, so on its volume, gone with this.
/// Its path is empty when nothing can be written there.
class BundleWorkshop final {
 public:
  explicit BundleWorkshop(const std::filesystem::path &bundle);
  ~BundleWorkshop();

  BundleWorkshop(const BundleWorkshop &) = delete;
  BundleWorkshop &operator=(const BundleWorkshop &) = delete;

  const std::filesystem::path &path() const { return path_; }

 private:
  std::filesystem::path path_;
};

/// Puts the app `next` where `bundle` is, in one step: there is a whole app
/// there at any moment. False, with the reason in `errno`, when it cannot.
bool replaceBundle(const std::filesystem::path &bundle, const std::filesystem::path &next);

} // namespace rnwebos
