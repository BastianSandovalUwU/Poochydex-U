#pragma once

namespace network {

void initialize();
void shutdown();

// Blocking: call only from a worker thread, never from the main loop.
bool connect();

bool isConnected();

} // namespace network
