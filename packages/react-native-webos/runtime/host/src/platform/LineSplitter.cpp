#include "SimulatorChannel.h"

#include <utility>

namespace rnwebos {

namespace {

constexpr std::size_t kMaxLine = 4096;

} // namespace

std::vector<std::string> LineSplitter::add(std::string_view bytes) {
  std::vector<std::string> lines;
  pending_.append(bytes);
  auto end = pending_.find('\n');
  while (end != std::string::npos) {
    auto line = pending_.substr(0, end);
    pending_.erase(0, end + 1);
    end = pending_.find('\n');
    if (!line.empty()) lines.push_back(std::move(line));
  }
  if (pending_.size() > kMaxLine) pending_.clear();
  return lines;
}

} // namespace rnwebos
