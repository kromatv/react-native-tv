#include "HttpGet.h"
#include "LoopbackServer.test.h"
#include "NetworkError.h"

#include <doctest/doctest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stop_token>
#include <string>
#include <thread>

namespace rnwebos {

namespace {

using namespace std::chrono_literals;
using testing::LoopbackServer;

std::thread answerOnce(const LoopbackServer &server, std::string response) {
  return std::thread([&server, response = std::move(response)] {
    const int socket = server.accept(5s);
    testing::readUntil(socket, "\r\n\r\n");
    testing::writeAll(socket, response);
    ::close(socket);
  });
}

std::string contentOf(const std::filesystem::path &file) {
  std::ifstream input(file, std::ios::binary);
  return {std::istreambuf_iterator<char>(input), {}};
}

struct Destination {
  ~Destination() { std::filesystem::remove(file); }
  const std::filesystem::path file{std::filesystem::temp_directory_path() / "rn-webos-http-get-test"};
};

} // namespace

TEST_CASE("httpGet returns the body of a 200 answer") {
  LoopbackServer server;
  auto peer = answerOnce(server, "HTTP/1.1 200 OK\r\nContent-Length: 6\r\n\r\nbundle");

  const auto body = httpGet(server.url("http", "/index.bundle"));
  peer.join();

  CHECK(body == "bundle");
}

TEST_CASE("httpGet names the URL and the status of any other answer") {
  LoopbackServer server;
  const auto url = server.url("http", "/missing");
  auto peer = answerOnce(server, "HTTP/1.1 404 Not Found\r\nContent-Length: 4\r\n\r\ngone");

  CHECK_THROWS_WITH_AS(httpGet(url), (url + " answered 404:\ngone").c_str(), NetworkError);
  peer.join();
}

TEST_CASE("httpGet names a server it cannot reach") {
  const auto url = LoopbackServer().url("http");

  CHECK_THROWS_WITH_AS(httpGet(url), doctest::Contains(("Cannot reach " + url).c_str()), NetworkError);
}

TEST_CASE("httpGet gives up a server that does not answer when it is told to stop") {
  LoopbackServer server;
  std::stop_source stop;
  std::jthread later([&stop] {
    std::this_thread::sleep_for(100ms);
    stop.request_stop();
  });
  const auto begun = std::chrono::steady_clock::now();

  CHECK_THROWS_AS(httpGet(server.url("http"), stop.get_token()), NetworkError);

  CHECK(std::chrono::steady_clock::now() - begun < 5s);
}

TEST_CASE_FIXTURE(Destination, "httpGetFile writes the body to a file, and asks for its bytes") {
  LoopbackServer server;
  std::ofstream(file) << "what an earlier download left there";
  std::string asked;
  std::thread peer([&] {
    const int socket = server.accept(5s);
    asked = testing::readUntil(socket, "\r\n\r\n");
    testing::writeAll(socket, "HTTP/1.1 200 OK\r\nContent-Length: 9\r\n\r\ninstaller");
    ::close(socket);
  });

  httpGetFile(server.url("http", "/setup.exe"), file);
  peer.join();

  CHECK(contentOf(file) == "installer");
  CHECK(asked.find("Accept: application/octet-stream\r\n") != std::string::npos);
  CHECK(asked.find("User-Agent: react-native-webos\r\n") != std::string::npos);
}

TEST_CASE_FIXTURE(Destination, "httpGetFile names what stopped it") {
  LoopbackServer server;
  const auto url = server.url("http", "/setup.exe");
  auto peer = answerOnce(server, "HTTP/1.1 404 Not Found\r\nContent-Length: 4\r\n\r\ngone");

  CHECK_THROWS_WITH_AS(httpGetFile(url, file), (url + " answered 404").c_str(), NetworkError);
  peer.join();
  CHECK_THROWS_WITH_AS(httpGetFile(url, file / "x"), doctest::Contains("Cannot write"), NetworkError);
}

} // namespace rnwebos
