#include "network.h"

#include <atomic>

#include <nn/ac.h>

namespace network {

namespace {

std::atomic<bool> connected{false};

} // namespace

void initialize()
{
   ACInitialize();
}

void shutdown()
{
   connected = false;
   ACFinalize();
}

bool connect()
{
   connected = NNResult_IsSuccess(ACConnect());
   return connected;
}

bool isConnected()
{
   return connected;
}

} // namespace network
