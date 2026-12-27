#include "ControlChannel.h"

namespace rntizen::simulator {

namespace {

constexpr std::size_t kMaxLine = 65536;

} // namespace

void LineSplitter::add(std::string_view bytes, const std::function<void(const std::string &line)> &onLine) {
  pending_.append(bytes);
  auto end = pending_.find('\n');
  while (end != std::string::npos) {
    const auto line = pending_.substr(0, end);
    pending_.erase(0, end + 1);
    if (!line.empty()) onLine(line);
    end = pending_.find('\n');
  }
  if (pending_.size() > kMaxLine) pending_.clear();
}

} // namespace rntizen::simulator
