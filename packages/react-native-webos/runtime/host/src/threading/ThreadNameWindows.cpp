#include "ThreadName.h"

#include <windows.h>

namespace rnwebos {

void nameThisThread(const std::string &name) {
  SetThreadDescription(GetCurrentThread(), std::wstring(name.begin(), name.end()).c_str());
}

} // namespace rnwebos
