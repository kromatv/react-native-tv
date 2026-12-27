#include "SimulatorChannel.h"

namespace rnwebos {

namespace {

constexpr std::size_t kMaxLine = 4096;

} // namespace

void LineSplitter::add(std::string_view bytes, const std::function<void(std::string line)> &onLine) {
  pending_.append(bytes);
  auto end = pending_.find('\n');
  while (end != std::string::npos) {
    auto line = pending_.substr(0, end);
    pending_.erase(0, end + 1);
    end = pending_.find('\n');
    if (!line.empty()) onLine(std::move(line));
  }
  if (pending_.size() > kMaxLine) pending_.clear();
}

} // namespace rnwebos
