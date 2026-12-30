#include "Minisign.h"

#include "../network/Base64.h"
#include "UpdateError.h"

#include <monocypher-ed25519.h>
#include <monocypher.h>

#include <array>
#include <cstdint>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <utility>

namespace rnwebos {

namespace {

constexpr std::string_view kKeyAlgorithm = "Ed";
/// A signature of the file's BLAKE2b digest, which minisign has made since 0.11.
constexpr std::string_view kDigestAlgorithm = "ED";
constexpr std::string_view kTrustedComment = "trusted comment: ";
constexpr std::size_t kAlgorithmBytes = 2;
constexpr std::size_t kKeyIdBytes = 8;
constexpr std::size_t kKeyBytes = 32;
constexpr std::size_t kSignatureBytes = 64;
constexpr std::size_t kDigestBytes = 64;

const std::uint8_t *bytesOf(std::string_view text) {
  return reinterpret_cast<const std::uint8_t *>(text.data());
}

/// What minisign writes in base64: an algorithm, the id of a key, then a key or a signature.
struct Packet {
  std::string_view algorithm;
  std::string_view keyId;
  std::string_view content;
};

Packet packetOf(std::string_view bytes, std::size_t contentBytes, const char *problem) {
  if (bytes.size() != kAlgorithmBytes + kKeyIdBytes + contentBytes) throw UpdateError(problem);
  return {
      .algorithm = bytes.substr(0, kAlgorithmBytes),
      .keyId = bytes.substr(kAlgorithmBytes, kKeyIdBytes),
      .content = bytes.substr(kAlgorithmBytes + kKeyIdBytes),
  };
}

std::string decoded(std::string_view base64, const char *problem) {
  try {
    return decodeBase64(base64);
  } catch (const std::invalid_argument &) {
    throw UpdateError(problem);
  }
}

std::string_view takeLine(std::string_view &text) {
  const auto end = std::min(text.find('\n'), text.size());
  auto line = text.substr(0, end);
  text.remove_prefix(std::min(end + 1, text.size()));
  if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
  return line;
}

std::string digestOf(const std::filesystem::path &path) {
  constexpr std::size_t kChunkBytes = 256 * 1024;
  std::ifstream file(path, std::ios::binary);
  if (!file) throw UpdateError("cannot read the file to check");
  const auto chunk = std::make_unique<char[]>(kChunkBytes);
  crypto_blake2b_ctx digest;
  crypto_blake2b_init(&digest, kDigestBytes);
  while (file) {
    file.read(chunk.get(), kChunkBytes);
    crypto_blake2b_update(&digest, reinterpret_cast<const std::uint8_t *>(chunk.get()), static_cast<std::size_t>(file.gcount()));
  }
  if (file.bad()) throw UpdateError("cannot read the file to check");
  std::string bytes(kDigestBytes, '\0');
  crypto_blake2b_final(&digest, reinterpret_cast<std::uint8_t *>(bytes.data()));
  return bytes;
}

void requireSigned(std::string_view signature, std::string_view key, const std::string &message, const char *problem) {
  if (crypto_ed25519_check(bytesOf(signature), bytesOf(key), bytesOf(message), message.size()) != 0) {
    throw UpdateError(problem);
  }
}

} // namespace

std::string checkSignature(const std::filesystem::path &file, std::string_view signature, std::string_view publicKey) {
  constexpr const char *kBadKey = "the app's public key is not one of minisign";
  constexpr const char *kBadSignature = "the signature is not one of minisign";
  const auto keyBytes = decoded(publicKey, kBadKey);
  const auto key = packetOf(keyBytes, kKeyBytes, kBadKey);
  if (key.algorithm != kKeyAlgorithm) throw UpdateError(kBadKey);

  takeLine(signature);
  const auto signedBytes = decoded(takeLine(signature), kBadSignature);
  const auto comment = takeLine(signature);
  const auto commentSignature = decoded(takeLine(signature), kBadSignature);
  const auto packet = packetOf(signedBytes, kSignatureBytes, kBadSignature);
  if (packet.algorithm != kDigestAlgorithm || !comment.starts_with(kTrustedComment) ||
      commentSignature.size() != kSignatureBytes) {
    throw UpdateError(kBadSignature);
  }
  if (packet.keyId != key.keyId) throw UpdateError("the file is signed with another key");

  std::string trusted(comment.substr(kTrustedComment.size()));
  requireSigned(packet.content, key.content, digestOf(file), "the file is not the one that was signed");
  requireSigned(
      commentSignature, key.content, std::string(packet.content) + trusted, "the comment of the signature was changed");
  return trusted;
}

} // namespace rnwebos
