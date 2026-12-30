#include "ImageFetcher.h"

#include "../network/Base64.h"
#include "../network/HttpEngine.h"
#include "../threading/MainThread.h"

#include <atomic>
#include <format>
#include <functional>
#include <list>
#include <stdexcept>
#include <unordered_map>

namespace rnwebos {

class ImageFetch {
 public:
  explicit ImageFetch(std::function<void(FetchedImage)> done) : done_(std::move(done)) {}

  void deliver(FetchedImage image) const {
    done_(std::move(image));
  }

 private:
  std::function<void(FetchedImage)> done_;
};

namespace {

constexpr std::size_t kCacheBytes = 48u << 20;
constexpr std::chrono::milliseconds kTimeout{60000};

struct StringHash {
  using is_transparent = void;

  std::size_t operator()(std::string_view text) const {
    return std::hash<std::string_view>{}(text);
  }
};

class ByteCache {
 public:
  std::shared_ptr<const std::string> find(const std::string &uri) {
    auto found = entries_.find(uri);
    if (found == entries_.end()) return nullptr;
    order_.splice(order_.begin(), order_, found->second.position);
    return found->second.bytes;
  }

  void insert(const std::string &uri, std::shared_ptr<const std::string> bytes) {
    if (bytes->size() > kCacheBytes / 4 || entries_.contains(uri)) return;
    size_ += bytes->size();
    order_.push_front(uri);
    entries_[uri] = {std::move(bytes), order_.begin()};
    while (size_ > kCacheBytes && !order_.empty()) {
      auto oldest = entries_.find(order_.back());
      size_ -= oldest->second.bytes->size();
      entries_.erase(oldest);
      order_.pop_back();
    }
  }

 private:
  struct Entry {
    std::shared_ptr<const std::string> bytes;
    std::list<std::string>::iterator position;
  };

  std::unordered_map<std::string, Entry, StringHash, std::equal_to<>> entries_;
  std::list<std::string> order_;
  std::size_t size_{0};
};

ByteCache &byteCache() {
  static ByteCache cache;
  return cache;
}

HttpEngine &imageEngine() {
  static auto *engine = new HttpEngine();
  return *engine;
}

int nextRequestId() {
  static std::atomic next{1};
  return next++;
}

void deliverOnMainThread(const std::weak_ptr<ImageFetch> &fetch, FetchedImage image) {
  runOnMainThread([fetch, image = std::move(image)]() mutable {
    if (auto alive = fetch.lock()) alive->deliver(std::move(image));
  });
}

FetchedImage decodeDataUri(const std::string &uri) {
  const auto comma = uri.find(',');
  if (comma == std::string::npos) return {.bytes = nullptr, .error = "Malformed data URI"};
  const auto header = uri.substr(0, comma);
  const auto payload = std::string_view(uri).substr(comma + 1);
  if (header.find(";base64") == std::string::npos) {
    return {.bytes = std::make_shared<const std::string>(payload), .error = {}};
  }
  try {
    return {.bytes = std::make_shared<const std::string>(decodeBase64(payload)), .error = {}};
  } catch (const std::invalid_argument &error) {
    return {.bytes = nullptr, .error = error.what()};
  }
}

void download(const facebook::react::ImageSource &source, const std::weak_ptr<ImageFetch> &fetch) {
  downloadImage(source, [fetch, uri = source.uri](ImageAnswer answer) {
    if (!answer.error.empty()) {
      deliverOnMainThread(fetch, {.bytes = nullptr, .error = std::move(answer.error), .status = answer.status});
      return;
    }
    auto bytes = std::make_shared<const std::string>(std::move(answer.body));
    runOnMainThread([fetch, uri, bytes, status = answer.status] {
      byteCache().insert(uri, bytes);
      if (auto alive = fetch.lock()) alive->deliver({.bytes = bytes, .error = {}, .status = status});
    });
  });
}

} // namespace

void downloadImage(const facebook::react::ImageSource &source, std::function<void(ImageAnswer)> done) {
  auto answer = std::make_shared<ImageAnswer>();
  imageEngine().start(
      HttpRequest{.id = nextRequestId(), .method = "GET", .url = source.uri, .headers = source.headers, .body = {}, .timeout = kTimeout},
      HttpResponseHandler{
          .onResponse = [answer](long status, const folly::dynamic &, const std::string &) { answer->status = static_cast<int>(status); },
          .onBody = [answer](std::string body) { answer->body = std::move(body); },
          .onComplete =
              [answer, done = std::move(done)](std::string error, bool) {
                const bool answered = answer->status >= 200 && answer->status < 300;
                answer->error = error.empty() && !answered ? std::format("HTTP {}", answer->status) : std::move(error);
                done(std::move(*answer));
              },
      });
}

bool isFetchedUri(std::string_view uri) {
  const auto colon = uri.find(':');
  if (colon == std::string_view::npos) return false;
  const auto scheme = uri.substr(0, colon);
  return scheme == "http" || scheme == "https" || scheme == "data";
}

std::shared_ptr<ImageFetch> fetchImage(const facebook::react::ImageSource &source, std::function<void(FetchedImage)> done) {
  auto fetch = std::make_shared<ImageFetch>(std::move(done));
  const std::weak_ptr<ImageFetch> weak = fetch;
  if (source.uri.starts_with("data:")) {
    deliverOnMainThread(weak, decodeDataUri(source.uri));
  } else if (auto cached = byteCache().find(source.uri)) {
    deliverOnMainThread(weak, {.bytes = std::move(cached), .error = {}, .status = 200});
  } else {
    download(source, weak);
  }
  return fetch;
}

} // namespace rnwebos
