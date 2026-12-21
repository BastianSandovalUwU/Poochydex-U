#pragma once

#include <string>

namespace http {

struct Response {
   bool completed = false;
   long statusCode = 0;
   std::string body;
   std::string errorMessage;
   unsigned long elapsedMilliseconds = 0;
};

bool initialize();
void shutdown();
void requestAbort();

// Blocking: call only from a worker thread, never from the main loop.
Response get(const std::string &url);

} // namespace http
