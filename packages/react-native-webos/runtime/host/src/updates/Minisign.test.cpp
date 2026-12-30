#include "Minisign.h"
#include "SignedInstaller.test.h"
#include "TestDirectory.test.h"
#include "UpdateError.h"

#include <doctest/doctest.h>

namespace rnwebos {

namespace {

using namespace testing;

std::string replaced(std::string text, std::string_view from, std::string_view to) {
  return text.replace(text.find(from), from.size(), to);
}

} // namespace

TEST_CASE_FIXTURE(TestDirectory, "checkSignature returns the comment signed with the file") {
  const auto file = write("setup.exe", kInstaller);

  CHECK(checkSignature(file, kSignature, kPublicKey) == kComment);
  CHECK(checkSignature(file, replaced(kSignature, "key\n", "key\r\n"), kPublicKey) == kComment);
}

TEST_CASE_FIXTURE(TestDirectory, "checkSignature refuses a file, a comment or a key that is another") {
  const auto file = write("setup.exe", kInstaller);
  const auto other = write("other.exe", "the installer.");

  CHECK_THROWS_WITH_AS(
      checkSignature(other, kSignature, kPublicKey), "the file is not the one that was signed", UpdateError);
  CHECK_THROWS_WITH_AS(
      checkSignature(file, replaced(kSignature, "version:1.3.0", "version:9.9.9"), kPublicKey),
      "the comment of the signature was changed", UpdateError);
  CHECK_THROWS_WITH_AS(
      checkSignature(file, kSignature, kOtherPublicKey), "the file is signed with another key", UpdateError);
  CHECK_THROWS_WITH_AS(
      checkSignature(path / "missing.exe", kSignature, kPublicKey), "cannot read the file to check", UpdateError);
}

TEST_CASE_FIXTURE(TestDirectory, "checkSignature refuses what minisign does not write") {
  const auto file = write("setup.exe", kInstaller);

  for (const auto *signature : {"", "one line", "a\nb\nc\nd\n", kSignatureOfTheWholeFile}) {
    CAPTURE(signature);
    CHECK_THROWS_WITH_AS(
        checkSignature(file, signature, kPublicKey), "the signature is not one of minisign", UpdateError);
  }
  for (const auto *key : {"", "?", "RWRLVL34s6tn"}) {
    CAPTURE(key);
    CHECK_THROWS_WITH_AS(
        checkSignature(file, kSignature, key), "the app's public key is not one of minisign", UpdateError);
  }
}

} // namespace rnwebos
