#include "FileUri.h"

#include <doctest.h>

using namespace rnwebos;

TEST_CASE("fileUri escapes what a URI cannot hold") {
  CHECK(fileUri("/media/data/") == "file:///media/data/");
  CHECK(fileUri("/data/My File\xc3\xa9 100%#1?.txt") == "file:///data/My%20File%C3%A9%20100%25%231%3F.txt");
}

TEST_CASE("fileUri puts a slash before the drive of a Windows path, else its letter would name a host") {
  CHECK(fileUri("C:/Users/me/app/") == "file:///C:/Users/me/app/");
}

TEST_CASE("pathOfFileUri decodes a file URI's percent escapes and drops its query and fragment") {
  CHECK(pathOfFileUri("file:///data/My%20File%C3%A9.txt") == "/data/My File\xc3\xa9.txt");
  CHECK(pathOfFileUri("file:///data/a.txt?version=2") == "/data/a.txt");
  CHECK(pathOfFileUri("file:///data/a.txt#part") == "/data/a.txt");
  CHECK(pathOfFileUri("file:///data/100%25") == "/data/100%");
  CHECK(pathOfFileUri("file:///data/%zz%4") == "/data/%zz%4");
  CHECK(pathOfFileUri("file:///data/%4a") == "/data/J");
}

TEST_CASE("pathOfFileUri starts the path of a Windows computer with its drive") {
  CHECK(pathOfFileUri("file:///C:/Users/me/a%20b.txt") == "C:/Users/me/a b.txt");
  CHECK(pathOfFileUri("file:///c:/") == "c:/");
  CHECK(pathOfFileUri("file:///") == "/");
}

TEST_CASE("pathOfFileUri takes only the files of this computer") {
  CHECK(pathOfFileUri("file://localhost/etc/hosts") == "/etc/hosts");
  CHECK_FALSE(pathOfFileUri("file://example.com/etc/hosts").has_value());
  CHECK_FALSE(pathOfFileUri("https://example.com/file.txt").has_value());
  CHECK_FALSE(pathOfFileUri("/etc/hosts").has_value());
}
