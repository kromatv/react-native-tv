// Mbed TLS's entropy source (MBEDTLS_ENTROPY_HARDWARE_ALT): the kernel's
// generator through getrandom, which on a TV is runtime/compat's, through
// macOS's getentropy or through Windows' BCryptGenRandom.

#include <mbedtls/entropy.h>

#include "entropy_poll.h"

#if defined(_WIN32)
#include <windows.h>

#include <bcrypt.h>
#else
#include <errno.h>
#include <sys/random.h>
#endif

int mbedtls_hardware_poll(void *data, unsigned char *output, size_t length, size_t *written) {
  (void)data;
#if defined(_WIN32)
  *written = 0;
  if (BCryptGenRandom(NULL, output, (ULONG)length, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
  *written = length;
  return 0;
#elif defined(__APPLE__)
  *written = 0;
  if (getentropy(output, length) != 0) return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
  *written = length;
  return 0;
#else
  ssize_t received;
  do {
    received = getrandom(output, length, 0);
  } while (received < 0 && errno == EINTR);
  if (received < 0) return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
  *written = (size_t)received;
  return 0;
#endif
}
