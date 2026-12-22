#include "detail_loader.h"

#include <cstdio>
#include <utility>

#include "api/pokeapi.h"
#include "cache/sd_cache.h"
#include "net/http.h"
#include "net/network.h"
#include "platform/worker_thread.h"

namespace api {

namespace {

constexpr int kFileNameSize = 16;
constexpr const char *kUnexpectedResponse = "PokeAPI sent an unexpected response";

std::string detailCachePath(int number)
{
   char fileName[kFileNameSize];
   std::snprintf(fileName, sizeof(fileName), "%04d.json", number);
   return std::string(cache::kPokemonFolder) + "/" + fileName;
}

std::string abilityCachePath(const std::string &identifier)
{
   return std::string(cache::kAbilityFolder) + "/" + identifier + ".json";
}

bool fetch(http::Client &client, const std::string &url, std::string &responseBody,
           std::string &errorMessage)
{
   http::Response response = client.get(url);
   if (!response.isSuccessful()) {
      errorMessage = response.errorMessage;
      return false;
   }
   responseBody = std::move(response.body);
   return true;
}

// Many Pokemon share the same abilities, so their names are saved on their own.
bool loadAbilityName(http::Client &client, PokemonAbility &ability, std::string &errorMessage)
{
   const std::string cachePath = abilityCachePath(ability.identifier);
   std::string savedJson;
   if (cache::readFile(cachePath, savedJson)) {
      const std::optional<LocalizedText> savedName = parseSavedText(savedJson);
      if (savedName) {
         ability.name = *savedName;
         return true;
      }
   }

   std::string responseBody;
   if (!fetch(client, abilityUrl(ability.identifier), responseBody, errorMessage)) return false;
   if (!readAbilityName(responseBody, ability.name)) {
      errorMessage = kUnexpectedResponse;
      return false;
   }
   cache::writeFile(cachePath, serializeText(ability.name));
   return true;
}

} // namespace

DetailLoader::DetailLoader()
   : reader(&DetailLoader::runWorker, this, State::Unread),
     downloader(&DetailLoader::runWorker, this, State::Unsaved)
{
}

DetailLoader::~DetailLoader()
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      isStopping = true;
   }
   workAvailable.notify_all();
   reader.join();
   downloader.join();
}

void DetailLoader::request(std::vector<int> numbers)
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      requestedNumbers = std::move(numbers);
      forgetFailures();
   }
   workAvailable.notify_all();
}

void DetailLoader::retry()
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      isReconnecting = true;
      forgetFailures();
   }
   workAvailable.notify_all();
}

const PokemonDetail *DetailLoader::find(int number) const
{
   std::lock_guard<std::mutex> lock(mutex);
   return stateOf(number) == State::Ready ? &entries.at(number).detail : nullptr;
}

std::string DetailLoader::errorMessage(int number) const
{
   std::lock_guard<std::mutex> lock(mutex);
   return stateOf(number) == State::Failed ? entries.at(number).errorMessage : "";
}

void DetailLoader::runWorker(State pendingState)
{
   platform::lowerCurrentThreadPriority();
   http::Client client;

   std::unique_lock<std::mutex> lock(mutex);
   while (true) {
      workAvailable.wait(lock, [&] { return isStopping || nextNumber(pendingState); });
      if (isStopping) return;

      const int number = *nextNumber(pendingState);
      lock.unlock();
      Entry entry =
         pendingState == State::Unread ? readSaved(number) : download(client, number);
      lock.lock();
      entries[number] = std::move(entry);
      workAvailable.notify_all();
   }
}

std::optional<int> DetailLoader::nextNumber(State state) const
{
   for (int number : requestedNumbers) {
      if (stateOf(number) == state) return number;
   }
   return std::nullopt;
}

DetailLoader::State DetailLoader::stateOf(int number) const
{
   const auto entry = entries.find(number);
   return entry == entries.end() ? State::Unread : entry->second.state;
}

void DetailLoader::forgetFailures()
{
   for (int number : requestedNumbers) {
      if (stateOf(number) == State::Failed) entries.at(number).state = State::Unsaved;
   }
}

DetailLoader::Entry DetailLoader::readSaved(int number) const
{
   std::string savedJson;
   if (!cache::readFile(detailCachePath(number), savedJson)) return {State::Unsaved, {}, ""};
   std::optional<PokemonDetail> detail = parseSavedDetail(savedJson);
   if (!detail) return {State::Unsaved, {}, ""};
   return {State::Ready, std::move(*detail), ""};
}

DetailLoader::Entry DetailLoader::download(http::Client &client, int number)
{
   Entry entry;
   if (downloadDetail(client, number, entry.detail, entry.errorMessage)) {
      cache::writeFile(detailCachePath(number), serializeDetail(entry.detail));
      entry.state = State::Ready;
   } else {
      entry.state = entry.errorMessage.empty() ? State::Unsaved : State::Failed;
   }
   return entry;
}

// Without an error message it did not fail: it stopped because another Pokemon is more urgent.
bool DetailLoader::downloadDetail(http::Client &client, int number, PokemonDetail &detail,
                                  std::string &errorMessage)
{
   if (!connect()) {
      errorMessage = "No internet connection";
      return false;
   }

   std::string pokemonBody;
   std::string speciesBody;
   if (!isMostUrgent(number)) return false;
   if (!fetch(client, pokemonUrl(number), pokemonBody, errorMessage)) return false;
   if (!isMostUrgent(number)) return false;
   if (!fetch(client, speciesUrl(number), speciesBody, errorMessage)) return false;
   if (!readPokemon(std::move(pokemonBody), detail) || !readSpecies(speciesBody, detail)) {
      errorMessage = kUnexpectedResponse;
      return false;
   }
   for (PokemonAbility &ability : detail.abilities) {
      if (!isMostUrgent(number)) return false;
      if (!loadAbilityName(client, ability, errorMessage)) return false;
   }
   return true;
}

// Connecting can take several seconds, so it is only tried again when the user asks for it.
bool DetailLoader::connect()
{
   bool shouldReconnect;
   {
      std::lock_guard<std::mutex> lock(mutex);
      shouldReconnect = std::exchange(isReconnecting, false);
   }
   return shouldReconnect ? network::connect() : network::waitForConnection();
}

bool DetailLoader::isMostUrgent(int number) const
{
   std::lock_guard<std::mutex> lock(mutex);
   return nextNumber(State::Unsaved) == number;
}

} // namespace api
