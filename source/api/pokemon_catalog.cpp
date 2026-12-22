#include "pokemon_catalog.h"

#include "cache/sd_cache.h"
#include "net/http.h"
#include "net/network.h"
#include "platform/worker_thread.h"

namespace api {

namespace {

constexpr const char *kListCachePath = "pokemon_list.json";

} // namespace

PokemonCatalog::~PokemonCatalog()
{
   if (worker.joinable()) worker.join();
}

void PokemonCatalog::startLoading()
{
   if (status() == CatalogStatus::Loading) return;
   if (worker.joinable()) worker.join();

   currentStatus = CatalogStatus::Loading;
   worker = std::thread(&PokemonCatalog::load, this);
}

CatalogStatus PokemonCatalog::status() const
{
   std::lock_guard<std::mutex> lock(mutex);
   return currentStatus;
}

LoadFailure PokemonCatalog::failure() const
{
   std::lock_guard<std::mutex> lock(mutex);
   return currentFailure;
}

bool PokemonCatalog::takeNewList(std::vector<PokemonSummary> &pokemonList)
{
   std::lock_guard<std::mutex> lock(mutex);
   if (newList.empty()) return false;

   pokemonList = std::move(newList);
   newList.clear();
   return true;
}

void PokemonCatalog::load()
{
   platform::lowerCurrentThreadPriority();

   if (currentJson.empty() && cache::readFile(kListCachePath, currentJson)) {
      publishList(parsePokemonList(currentJson));
   }

   if (!network::connect()) {
      finishLoading(CatalogStatus::Failed, {FailureReason::NoConnection, ""});
      return;
   }

   http::Client client;
   http::Response response = client.get(kPokemonListUrl);
   if (!response.isSuccessful()) {
      finishLoading(CatalogStatus::Failed,
                    {FailureReason::RequestFailed, response.errorMessage});
      return;
   }

   if (response.body != currentJson) {
      std::vector<PokemonSummary> pokemonList = parsePokemonList(response.body);
      if (pokemonList.empty()) {
         finishLoading(CatalogStatus::Failed, {FailureReason::UnexpectedResponse, ""});
         return;
      }
      publishList(std::move(pokemonList));
      cache::writeFile(kListCachePath, response.body);
      currentJson = std::move(response.body);
   }
   finishLoading(CatalogStatus::UpToDate);
}

void PokemonCatalog::publishList(std::vector<PokemonSummary> pokemonList)
{
   std::lock_guard<std::mutex> lock(mutex);
   newList = std::move(pokemonList);
}

void PokemonCatalog::finishLoading(CatalogStatus finalStatus, const LoadFailure &failure)
{
   std::lock_guard<std::mutex> lock(mutex);
   currentStatus = finalStatus;
   currentFailure = failure;
}

} // namespace api
