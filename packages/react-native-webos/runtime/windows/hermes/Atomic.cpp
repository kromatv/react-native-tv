// Hermes left this file out of its copy of LLVM's Support, whose call_once
// needs it with mingw-w64.

#include <atomic>

#include "llvh/Support/Atomic.h"

namespace llvh::sys {

void MemoryFence() {
  std::atomic_thread_fence(std::memory_order_seq_cst);
}

cas_flag CompareAndSwap(volatile cas_flag *value, cas_flag desired, cas_flag expected) {
  return __sync_val_compare_and_swap(value, expected, desired);
}

} // namespace llvh::sys
