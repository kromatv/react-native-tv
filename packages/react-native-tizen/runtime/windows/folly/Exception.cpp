// folly's exceptions for Windows read the layout Visual Studio's have. With
// mingw-w64 they are libc++abi's, as on every other system, so the file is
// compiled as on one, after all it includes.

#include <folly/lang/Exception.h>
#include <folly/lang/New.h>

#include <cxxabi.h>
#include <unwind.h>

#include <atomic>
#include <cassert>
#include <cstring>

#undef _WIN32
#include <folly/lang/Exception.cpp>
