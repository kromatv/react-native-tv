// What the runtime and libmpv would take from a glibc newer than 2.35 when they are built on a
// newer system: with it, one build runs from Ubuntu 22.04 on (docs/reference/steam-deck.md,
// section 2). Hidden, so no other library of the process gets them.

// Not _GNU_SOURCE: with it the headers turn strtol and scanf into the calls defined here.
#define _DEFAULT_SOURCE
#define _XOPEN_SOURCE 700

#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include <wchar.h>

#define OLDER_GLIBC __attribute__((visibility("hidden")))

// glibc 2.38, the calls of C23.
OLDER_GLIBC long __isoc23_strtol(const char *text, char **end, int base) {
  return strtol(text, end, base);
}

OLDER_GLIBC long long __isoc23_strtoll(const char *text, char **end, int base) {
  return strtoll(text, end, base);
}

OLDER_GLIBC unsigned long __isoc23_strtoul(const char *text, char **end, int base) {
  return strtoul(text, end, base);
}

OLDER_GLIBC unsigned long long __isoc23_strtoull(const char *text, char **end, int base) {
  return strtoull(text, end, base);
}

OLDER_GLIBC long __isoc23_wcstol(const wchar_t *text, wchar_t **end, int base) {
  return wcstol(text, end, base);
}

OLDER_GLIBC int __isoc23_vsscanf(const char *text, const char *format, va_list arguments) {
  return vsscanf(text, format, arguments);
}

OLDER_GLIBC int __isoc23_sscanf(const char *text, const char *format, ...) {
  va_list arguments;
  va_start(arguments, format);
  const int read = vsscanf(text, format, arguments);
  va_end(arguments);
  return read;
}

OLDER_GLIBC int __isoc23_fscanf(FILE *file, const char *format, ...) {
  va_list arguments;
  va_start(arguments, format);
  const int read = vfscanf(file, format, arguments);
  va_end(arguments);
  return read;
}

// glibc 2.38 has a second fmod, which leaves errno alone.
double fmod_since_2_2_5(double value, double divisor);
float fmodf_since_2_2_5(float value, float divisor);
__asm__(".symver fmod_since_2_2_5, fmod@GLIBC_2.2.5");
__asm__(".symver fmodf_since_2_2_5, fmodf@GLIBC_2.2.5");

OLDER_GLIBC double fmod(double value, double divisor) {
  return fmod_since_2_2_5(value, divisor);
}

OLDER_GLIBC float fmodf(float value, float divisor) {
  return fmodf_since_2_2_5(value, divisor);
}

// glibc 2.38, the copies of BSD.
OLDER_GLIBC size_t strlcpy(char *target, const char *source, size_t size) {
  const size_t length = strlen(source);
  if (size == 0) return length;
  const size_t copied = length < size ? length : size - 1;
  memcpy(target, source, copied);
  target[copied] = '\0';
  return length;
}

OLDER_GLIBC size_t strlcat(char *target, const char *source, size_t size) {
  const size_t length = strnlen(target, size);
  return length + strlcpy(target + length, source, size - length);
}

OLDER_GLIBC size_t wcslcpy(wchar_t *target, const wchar_t *source, size_t size) {
  const size_t length = wcslen(source);
  if (size == 0) return length;
  const size_t copied = length < size ? length : size - 1;
  wmemcpy(target, source, copied);
  target[copied] = L'\0';
  return length;
}

OLDER_GLIBC size_t wcslcat(wchar_t *target, const wchar_t *source, size_t size) {
  const size_t length = wcsnlen(target, size);
  return length + wcslcpy(target + length, source, size - length);
}

// glibc 2.36.
OLDER_GLIBC uint32_t arc4random(void) {
  uint32_t number = 0;
  while (getrandom(&number, sizeof number, 0) != (ssize_t)sizeof number) {
    if (errno != EINTR) abort();
  }
  return number;
}
