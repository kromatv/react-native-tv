// folly's own redefines the types of Visual Studio's headers, which mingw-w64's
// already have.

#pragma once

#include <basetsd.h>
#include <sys/types.h>

using uid_t = int;
using gid_t = int;
