#include "ThreadName.h"

#include <pthread.h>

#include <string>

namespace rnwebos {

void nameThisThread(std::string_view name) {
#if defined(__APPLE__)
  pthread_setname_np(std::string(name).c_str());
#else
  pthread_setname_np(pthread_self(), std::string(name.substr(0, 15)).c_str());
#endif
}

} // namespace rnwebos
