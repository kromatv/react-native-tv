// folly declares a dup of its own beside the C library's, which leaves React
// Native's call to it ambiguous: forced in front of the file that makes it.

#pragma once

#include <folly/portability/Unistd.h>

#define dup _dup
