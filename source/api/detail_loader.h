#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>
#include <unordered_map>
#include <vector>

#include "api/load_failure.h"
#include "api/pokemon_detail.h"

namespace http {
class Client;
}

namespace api {

// Loads the details of the Pokemon in the background. One thread reads the ones saved on the SD
// card and another one downloads the rest from PokeAPI, so that a slow connection never delays
// what is already saved. Loaded details stay in memory, about 1 KB each.
class DetailLoader {
public:
   DetailLoader();
   ~DetailLoader();
   DetailLoader(const DetailLoader &) = delete;
   DetailLoader &operator=(const DetailLoader &) = delete;

   // Replaces the previous request. The first numbers are the most urgent ones, and the ones that
   // failed before are tried again.
   void request(std::vector<int> numbers);

   // Connects to the internet again and repeats the last request.
   void retry();

   // Returns nullptr while the detail is not ready. The pointer is valid until the loader is
   // destroyed.
   const PokemonDetail *find(int number) const;

   // Empty unless the last attempt to load that Pokemon failed.
   std::optional<LoadFailure> failure(int number) const;

private:
   enum class State {
      Unread,
      Unsaved,
      Ready,
      Failed,
   };

   struct Entry {
      State state = State::Unread;
      PokemonDetail detail;
      std::optional<LoadFailure> failure;
   };

   // Each thread works on the requested Pokemon that are in one state.
   void runWorker(State pendingState);
   std::optional<int> nextNumber(State state) const;
   State stateOf(int number) const;
   void forgetFailures();

   Entry readSaved(int number) const;
   Entry download(http::Client &client, int number);
   bool downloadDetail(http::Client &client, int number, PokemonDetail &detail,
                       std::optional<LoadFailure> &failure);
   bool connect();
   bool isMostUrgent(int number) const;

   mutable std::mutex mutex;
   std::condition_variable workAvailable;
   std::vector<int> requestedNumbers;
   std::unordered_map<int, Entry> entries;
   bool isReconnecting = false;
   bool isStopping = false;

   std::thread reader;
   std::thread downloader;
};

} // namespace api
