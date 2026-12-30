#include "AppBundle.h"

#include "ProgramPlaces.h"

#include <crt_externs.h>
#include <spawn.h>
#include <sys/stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <system_error>

namespace rnwebos {

namespace fs = std::filesystem;

fs::path bundleOfProgram() {
  const auto bundle = executableDirectory().parent_path().parent_path();
  return bundle.extension() == ".app" ? bundle : fs::path();
}

bool runCommand(std::vector<std::string> command) {
  std::vector<char *> arguments;
  for (auto &argument : command) arguments.push_back(argument.data());
  arguments.push_back(nullptr);
  pid_t child = 0;
  if (posix_spawn(&child, arguments.front(), nullptr, nullptr, arguments.data(), *_NSGetEnviron()) != 0) return false;
  int status = 0;
  while (waitpid(child, &status, 0) < 0) {
    if (errno != EINTR) return false;
  }
  return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

BundleWorkshop::BundleWorkshop(const fs::path &bundle) {
  auto pattern = (bundle.parent_path() / ".update-XXXXXX").string();
  if (mkdtemp(pattern.data()) != nullptr) path_ = pattern;
}

BundleWorkshop::~BundleWorkshop() {
  std::error_code error;
  if (!path_.empty()) fs::remove_all(path_, error);
}

bool replaceBundle(const fs::path &bundle, const fs::path &next) {
  if (renamex_np(next.c_str(), bundle.c_str(), RENAME_SWAP) == 0) return true;
  return errno == ENOENT && renamex_np(next.c_str(), bundle.c_str(), RENAME_EXCL) == 0;
}

} // namespace rnwebos
