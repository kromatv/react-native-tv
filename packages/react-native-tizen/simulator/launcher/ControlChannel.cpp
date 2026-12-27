#if !defined(_WIN32)

#include "ControlChannel.h"

#include <Ecore.h>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <utility>

namespace rntizen::simulator {

namespace {

class Fifo final : public ControlChannel {
 public:
  Fifo(int fifo, OnLine onLine)
      : fifo_(fifo),
        onLine_(std::move(onLine)),
        handler_(ecore_main_fd_handler_add(fifo, ECORE_FD_READ, onReadable, this, nullptr, nullptr)) {}

  ~Fifo() override {
    ecore_main_fd_handler_del(handler_);
  }

  Fifo(const Fifo &) = delete;
  Fifo &operator=(const Fifo &) = delete;

 private:
  static Eina_Bool onReadable(void *self, Ecore_Fd_Handler *) {
    auto &channel = *static_cast<Fifo *>(self);
    std::array<char, 4096> buffer{};
    const auto count = read(channel.fifo_, buffer.data(), buffer.size());
    if (count <= 0) return ECORE_CALLBACK_RENEW;
    for (const auto &line : channel.lines_.add({buffer.data(), static_cast<std::size_t>(count)})) channel.onLine_(line);
    return ECORE_CALLBACK_RENEW;
  }

  const int fifo_;
  const OnLine onLine_;
  Ecore_Fd_Handler *const handler_;
  LineSplitter lines_;
};

} // namespace

std::unique_ptr<ControlChannel> ControlChannel::open(const std::string &path, OnLine onLine) {
  if (mkfifo(path.c_str(), S_IRUSR | S_IWUSR) != 0 && errno != EEXIST) return nullptr;
  // Read and write, so the FIFO never reports end of file between two writers.
  const int fifo = ::open(path.c_str(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
  if (fifo < 0) return nullptr;
  return std::make_unique<Fifo>(fifo, std::move(onLine));
}

} // namespace rntizen::simulator

#endif
