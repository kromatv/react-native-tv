#include "ThreadName.h"

#include <windows.h>

#include <string>

namespace rnwebos {

void nameThisThread(std::string_view name) {
  SetThreadDescription(GetCurrentThread(), std::wstring(name.begin(), name.end()).c_str());
}

} // namespace rnwebos
