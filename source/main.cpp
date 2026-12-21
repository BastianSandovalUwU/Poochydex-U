#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>

#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <curl/curl.h>
#include <jansson.h>
#include <nn/ac.h>
#include <whb/log.h>
#include <whb/log_console.h>
#include <whb/proc.h>

#include "net/http.h"

namespace {

constexpr const char *kPoochyDexApiUrl = "https://poochy-dex-api-node-js.vercel.app/api/pokemon";
constexpr const char *kPokeApiSpeciesUrl = "https://pokeapi.co/api/v2/pokemon-species/1/";
constexpr const char *kImgurIconUrl = "https://i.imgur.com/k5AzQ30.png";
constexpr int kFrameMilliseconds = 16;

// The WHB console is not thread-safe: every print and draw must hold this mutex.
std::mutex consoleMutex;

void printLine(const char *format, ...)
{
   char line[256];
   va_list arguments;
   va_start(arguments, format);
   vsnprintf(line, sizeof(line), format, arguments);
   va_end(arguments);

   std::lock_guard<std::mutex> lock(consoleMutex);
   WHBLogPrint(line);
}

void printResponseSummary(const char *label, const http::Response &response)
{
   if (response.completed) {
      printLine("[%s] HTTP %ld  %u bytes  %lu ms", label, response.statusCode,
                (unsigned)response.body.size(), response.elapsedMilliseconds);
   } else {
      printLine("[%s] ERROR: %s (%lu ms)", label, response.errorMessage.c_str(),
                response.elapsedMilliseconds);
   }
}

bool connectToNetwork()
{
   ACInitialize();
   if (NNResult_IsFailure(ACConnect())) {
      printLine("ACConnect failed: is the Wii U connected to the internet?");
      return false;
   }

   uint32_t ipAddress = 0;
   ACGetAssignedAddress(&ipAddress);
   printLine("Network OK. IP: %u.%u.%u.%u",
             (ipAddress >> 24) & 0xFF, (ipAddress >> 16) & 0xFF,
             (ipAddress >> 8) & 0xFF, ipAddress & 0xFF);
   return true;
}

void testPoochyDexApi()
{
   http::Response response = http::get(kPoochyDexApiUrl);
   printResponseSummary("PoochyDex API", response);
   if (!response.completed || response.statusCode != 200) return;

   json_error_t parseError;
   json_t *root = json_loadb(response.body.data(), response.body.size(), 0, &parseError);
   if (!root) {
      printLine("  Invalid JSON: %s (line %d)", parseError.text, parseError.line);
      return;
   }

   json_t *pokemonList = json_object_get(root, "data");
   if (json_is_array(pokemonList) && json_array_size(pokemonList) > 0) {
      size_t pokemonCount = json_array_size(pokemonList);
      json_t *firstPokemon = json_array_get(pokemonList, 0);
      json_t *lastPokemon = json_array_get(pokemonList, pokemonCount - 1);
      printLine("  %u Pokemon. First: #%lld %s  Last: #%lld %s",
                (unsigned)pokemonCount,
                json_integer_value(json_object_get(firstPokemon, "number")),
                json_string_value(json_object_get(firstPokemon, "name")),
                json_integer_value(json_object_get(lastPokemon, "number")),
                json_string_value(json_object_get(lastPokemon, "name")));
   } else {
      printLine("  Response has no 'data' array");
   }
   json_decref(root);
}

const char *findSpanishGenus(json_t *species)
{
   size_t genusIndex;
   json_t *genusEntry;
   json_array_foreach(json_object_get(species, "genera"), genusIndex, genusEntry) {
      json_t *language = json_object_get(genusEntry, "language");
      const char *languageName = json_string_value(json_object_get(language, "name"));
      if (languageName && strcmp(languageName, "es") == 0) {
         return json_string_value(json_object_get(genusEntry, "genus"));
      }
   }
   return "(no Spanish genus)";
}

void testPokeApi()
{
   http::Response response = http::get(kPokeApiSpeciesUrl);
   printResponseSummary("PokeAPI", response);
   if (!response.completed || response.statusCode != 200) return;

   json_t *species = json_loadb(response.body.data(), response.body.size(), 0, nullptr);
   if (!species) {
      printLine("  Invalid JSON");
      return;
   }

   printLine("  %s: %s", json_string_value(json_object_get(species, "name")),
             findSpanishGenus(species));
   json_decref(species);
}

bool hasPngSignature(const std::string &data)
{
   static const unsigned char pngSignature[] = {0x89, 'P', 'N', 'G'};
   return data.size() >= sizeof(pngSignature) &&
          memcmp(data.data(), pngSignature, sizeof(pngSignature)) == 0;
}

void testImgur()
{
   http::Response response = http::get(kImgurIconUrl);
   printResponseSummary("imgur", response);
   if (!response.completed) return;

   printLine("  %s", hasPngSignature(response.body) ? "Valid PNG signature" : "Not a PNG file");
}

void runNetworkTests()
{
   printLine("--- Phase 0: HTTPS test ---");
   if (connectToNetwork()) {
      if (!http::initialize()) {
         printLine("curl_global_init failed");
      } else {
         printLine("%s", curl_version());
         testPoochyDexApi();
         testPokeApi();
         testImgur();
      }
   }
   printLine("--- Tests finished. Press HOME to exit ---");
}

} // namespace

int main(int argc, char **argv)
{
   WHBProcInit();
   WHBLogConsoleInit();

   std::thread networkThread(runNetworkTests);

   while (WHBProcIsRunning()) {
      {
         std::lock_guard<std::mutex> lock(consoleMutex);
         WHBLogConsoleDraw();
      }
      OSSleepTicks(OSMillisecondsToTicks(kFrameMilliseconds));
   }

   http::requestAbort();
   networkThread.join();

   http::shutdown();
   ACFinalize();
   WHBLogConsoleFree();
   WHBProcShutdown();
   return 0;
}
