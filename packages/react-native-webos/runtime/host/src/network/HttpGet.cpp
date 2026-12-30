#include "HttpGet.h"

#include "NetworkError.h"
#include "PackagedRoots.h"

#include <curl/curl.h>

#include <format>
#include <fstream>
#include <memory>

namespace rnwebos {

namespace {

constexpr long kTimeoutSeconds = 120;
constexpr long kSilenceSeconds = 60;

using Easy = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;

std::size_t appendBody(char *data, std::size_t size, std::size_t count, void *body) {
  static_cast<std::string *>(body)->append(data, size * count);
  return size * count;
}

std::size_t writeBody(char *data, std::size_t size, std::size_t count, void *file) {
  auto &output = *static_cast<std::ofstream *>(file);
  output.write(data, static_cast<std::streamsize>(size * count));
  return output ? size * count : 0;
}

/// libcurl calls it about once a second, and ends the transfer when it returns anything but 0.
int isStopped(void *stop, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
  return static_cast<const std::stop_token *>(stop)->stop_requested() ? 1 : 0;
}

Easy request(const std::string &url, const std::stop_token &stop) {
  Easy curl(curl_easy_init(), &curl_easy_cleanup);
  if (!curl) throw NetworkError("libcurl could not start the request");
  curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str());
  // GitHub refuses a request that names no program.
  curl_easy_setopt(curl.get(), CURLOPT_USERAGENT, "react-native-webos");
  curl_easy_setopt(curl.get(), CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(curl.get(), CURLOPT_NOSIGNAL, 1L);
  curl_easy_setopt(curl.get(), CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
  curl_easy_setopt(curl.get(), CURLOPT_NOPROGRESS, 0L);
  curl_easy_setopt(curl.get(), CURLOPT_XFERINFOFUNCTION, isStopped);
  curl_easy_setopt(curl.get(), CURLOPT_XFERINFODATA, &stop);
  trustPackagedRoots(curl.get());
  return curl;
}

/// The status of the answer.
long perform(CURL *curl, const std::string &url) {
  if (const auto result = curl_easy_perform(curl); result != CURLE_OK) {
    throw NetworkError(std::format("Cannot reach {}: {}", url, curl_easy_strerror(result)));
  }
  long status = 0;
  curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
  return status;
}

} // namespace

std::string httpGet(const std::string &url, const std::stop_token &stop) {
  const auto curl = request(url, stop);
  std::string body;
  curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, appendBody);
  curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &body);
  curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT, kTimeoutSeconds);
  if (const auto status = perform(curl.get(), url); status != 200) {
    throw NetworkError(std::format("{} answered {}:\n{}", url, status, body));
  }
  return body;
}

void httpGetFile(const std::string &url, const std::filesystem::path &file, const std::stop_token &stop) {
  const auto curl = request(url, stop);
  std::ofstream output(file, std::ios::binary | std::ios::trunc);
  if (!output) throw NetworkError("Cannot write " + file.string());
  // An address of GitHub's API describes a file to whoever does not ask for its bytes.
  const std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(
      curl_slist_append(nullptr, "Accept: application/octet-stream"), &curl_slist_free_all);
  curl_easy_setopt(curl.get(), CURLOPT_HTTPHEADER, headers.get());
  curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, writeBody);
  curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &output);
  curl_easy_setopt(curl.get(), CURLOPT_LOW_SPEED_LIMIT, 1L);
  curl_easy_setopt(curl.get(), CURLOPT_LOW_SPEED_TIME, kSilenceSeconds);
  const auto status = perform(curl.get(), url);
  output.close();
  if (status != 200) throw NetworkError(std::format("{} answered {}", url, status));
  if (!output) throw NetworkError("Cannot write " + file.string());
}

} // namespace rnwebos
