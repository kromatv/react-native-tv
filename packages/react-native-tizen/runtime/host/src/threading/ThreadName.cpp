#include "ThreadName.h"

#include <pthread.h>

namespace rntizen {

void nameThisThread(const std::string &name) {
#if defined(__APPLE__)
  pthread_setname_np(name.c_str());
#else
  pthread_setname_np(pthread_self(), name.substr(0, 15).c_str());
#endif
}

} // namespace rntizen
