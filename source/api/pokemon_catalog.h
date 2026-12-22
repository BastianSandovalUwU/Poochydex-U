#pragma once

#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "api/load_failure.h"
#include "api/poochydex_api.h"

namespace api {

enum class CatalogStatus {
   Loading,
   UpToDate,
   Failed,
};

// Loads the Pokemon list on a worker thread: first the copy saved on the SD card, so it shows up
// right away, and then the current one from the API.
class PokemonCatalog {
public:
   PokemonCatalog() = default;
   ~PokemonCatalog();
   PokemonCatalog(const PokemonCatalog &) = delete;
   PokemonCatalog &operator=(const PokemonCatalog &) = delete;

   // Call it again to retry after a failure. Does nothing while a load is still running.
   void startLoading();

   CatalogStatus status() const;

   // Only has a meaning while the status is Failed.
   LoadFailure failure() const;

   // Returns false, leaving the list untouched, when nothing new arrived since the last call.
   bool takeNewList(std::vector<PokemonSummary> &pokemonList);

private:
   void load();
   void publishList(std::vector<PokemonSummary> pokemonList);
   void finishLoading(CatalogStatus finalStatus, const LoadFailure &failure = {});

   std::thread worker;
   std::string currentJson;

   mutable std::mutex mutex;
   CatalogStatus currentStatus = CatalogStatus::Failed;
   LoadFailure currentFailure;
   std::vector<PokemonSummary> newList;
};

} // namespace api
