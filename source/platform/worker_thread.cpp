#include "worker_thread.h"

#include <coreinit/thread.h>

namespace platform {

namespace {

// The main loop runs at 16. Higher numbers mean lower priority.
constexpr int kWorkerPriority = 20;

} // namespace

void lowerCurrentThreadPriority()
{
   OSSetThreadPriority(OSGetCurrentThread(), kWorkerPriority);
}

} // namespace platform
