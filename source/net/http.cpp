#include "http.h"

#include <atomic>
#include <coreinit/time.h>
#include <curl/curl.h>

#include "cacert_pem.h"

namespace http {

namespace {

constexpr const char *kUserAgent = "PoochydexU/0.1 (+libcurl)";
constexpr long kConnectTimeoutSeconds = 10;
constexpr long kTransferTimeoutSeconds = 30;

std::atomic<bool> abortRequested{false};

size_t appendToBody(char *data, size_t itemSize, size_t itemCount, void *bodyPointer)
{
   size_t byteCount = itemSize * itemCount;
   static_cast<std::string *>(bodyPointer)->append(data, byteCount);
   return byteCount;
}

int cancelIfAbortRequested(void *, curl_off_t, curl_off_t, curl_off_t, curl_off_t)
{
   return abortRequested.load() ? 1 : 0;
}

} // namespace

bool initialize()
{
   abortRequested = false;
   return curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK;
}

void shutdown()
{
   curl_global_cleanup();
}

void requestAbort()
{
   abortRequested = true;
}

Response get(const std::string &url)
{
   Response response;
   CURL *curl = curl_easy_init();
   if (!curl) {
      response.errorMessage = "curl_easy_init failed";
      return response;
   }

   curl_blob certificateBundle{};
   certificateBundle.data = const_cast<unsigned char *>(cacert_pem);
   certificateBundle.len = cacert_pem_size;
   certificateBundle.flags = CURL_BLOB_NOCOPY;

   char errorDetail[CURL_ERROR_SIZE] = {0};

   curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
   curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errorDetail);
   curl_easy_setopt(curl, CURLOPT_CAINFO_BLOB, &certificateBundle);
   // devkitPro's libcurl defaults to a system certificate folder the app cannot read;
   // loading it fails with CURLE_SSL_CACERT_BADFILE, so only the embedded bundle is used.
   curl_easy_setopt(curl, CURLOPT_CAPATH, nullptr);
   curl_easy_setopt(curl, CURLOPT_CAINFO, nullptr);
   curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
   curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
   curl_easy_setopt(curl, CURLOPT_USERAGENT, kUserAgent);
   curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
   curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");
   curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, kConnectTimeoutSeconds);
   curl_easy_setopt(curl, CURLOPT_TIMEOUT, kTransferTimeoutSeconds);
   curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
   curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, appendToBody);
   curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response.body);
   curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
   curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, cancelIfAbortRequested);

   OSTime startTime = OSGetTime();
   CURLcode resultCode = curl_easy_perform(curl);
   response.elapsedMilliseconds = (unsigned long)OSTicksToMilliseconds(OSGetTime() - startTime);

   if (resultCode == CURLE_OK) {
      response.completed = true;
      curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response.statusCode);
   } else {
      response.errorMessage = errorDetail[0] ? errorDetail : curl_easy_strerror(resultCode);
      response.errorMessage += " [" + std::to_string((int)resultCode) + "]";
   }

   curl_easy_cleanup(curl);
   return response;
}

} // namespace http
