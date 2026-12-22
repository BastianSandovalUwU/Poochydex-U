#include "network.h"

#include <atomic>
#include <mutex>

#include <nn/ac.h>

namespace network {

namespace {

std::atomic<bool> connected{false};

// Held during each attempt to connect.
std::mutex connectionMutex;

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
   std::lock_guard<std::mutex> lock(connectionMutex);
   connected = NNResult_IsSuccess(ACConnect());
   return connected;
}

bool waitForConnection()
{
   std::lock_guard<std::mutex> lock(connectionMutex);
   return connected;
}

bool isConnected()
{
   return connected;
}

} // namespace network
