#include "InstallerRun.h"

#include "../mounting/LogicalScreen.h"
#include "../platform/MainLoop.h"

#include <algorithm>
#include <string_view>
#include <utility>

namespace rnwebos {

namespace {

constexpr std::string_view kSetup = "--setup";
constexpr std::string_view kApp = "--app";

InstallerRun *&running() {
  static InstallerRun *run = nullptr;
  return run;
}

std::optional<std::filesystem::path> fileAfter(std::string_view name, std::span<char *const> arguments) {
  const auto named = std::ranges::find_if(arguments, [name](const char *argument) { return argument == name; });
  if (named == arguments.end() || std::next(named) == arguments.end()) return std::nullopt;
  return std::filesystem::path(*std::next(named));
}

} // namespace

std::unique_ptr<InstallerRun> InstallerRun::start(HostConfig &config, std::span<char *const> arguments) {
  if (!config.installer) return nullptr;
  auto program = fileAfter(kSetup, arguments);
  if (!program) program = downloadedApp(arguments);
  if (!program) return nullptr;
  const auto size = config.installer->size;
  const auto title = config.window ? config.window->title : config.installer->appKey;
  config.appKey = config.installer->appKey;
  config.window = WindowConfig{
      .title = title,
      .size = size,
      .minimum = size,
      .hasBorders = false,
  };
  config.updates.reset();
  setDesignScreen({.width = static_cast<float>(size.width), .height = static_cast<float>(size.height)});
  return std::make_unique<InstallerRun>(*std::move(program), fileAfter(kApp, arguments).value_or(std::filesystem::path()));
}

InstallerRun::InstallerRun(std::filesystem::path program, std::filesystem::path app)
    : program_(std::move(program)), app_(std::move(app)) {
  running() = this;
}

InstallerRun::~InstallerRun() {
  running() = nullptr;
}

InstallerRun *InstallerRun::current() {
  return running();
}

const std::filesystem::path &InstallerRun::program() const {
  return program_;
}

void InstallerRun::answer(InstallerAnswer answer) {
  if (following_.joinable()) return;
  answer_ = answer;
  following_ = std::jthread([this, answer] {
    followAnswer(answer, program_, app_);
    MainLoop::get().quit();
  });
}

int InstallerRun::exitCode() const {
  return static_cast<int>(answer_);
}

} // namespace rnwebos
