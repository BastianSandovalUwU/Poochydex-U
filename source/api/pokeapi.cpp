#include "pokeapi.h"

#include <algorithm>
#include <string_view>

#include "api/json.h"

namespace api {

namespace {

constexpr const char *kApiUrl = "https://pokeapi.co/api/v2/";
constexpr const char *kPicturesUrl =
   "https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/";
constexpr const char *kModelsFolder = "other/home/";
constexpr const char *kShinyModelsFolder = "other/home/shiny/";
constexpr std::string_view kMovesStart = "\"moves\":[";

// The moves are most of the response, up to 700 KB, and are not used. Parsing them would need
// several MB of memory. Their names and URLs never have brackets.
void removeMoves(std::string &responseBody)
{
   const size_t movesStart = responseBody.find(kMovesStart);
   if (movesStart == std::string::npos) return;

   const size_t firstMove = movesStart + kMovesStart.size();
   size_t movesEnd = firstMove;
   for (int openBrackets = 1; movesEnd < responseBody.size(); ++movesEnd) {
      if (responseBody[movesEnd] == '[') ++openBrackets;
      if (responseBody[movesEnd] == ']' && --openBrackets == 0) break;
   }
   responseBody.erase(firstMove, movesEnd - firstMove);
}

// Returns nullptr when the entry is in a language the app does not have.
std::string *selectLanguage(json_t *entry, LocalizedText &text)
{
   const std::string language = json::readString(json_object_get(entry, "language"), "name");
   if (language == "en") return &text.english;
   if (language == "es") return &text.spanish;
   return nullptr;
}

LocalizedText readTexts(json_t *entries, const char *textKey)
{
   LocalizedText text;
   size_t entryIndex;
   json_t *entry;
   json_array_foreach(entries, entryIndex, entry) {
      std::string *localizedText = selectLanguage(entry, text);
      if (localizedText) *localizedText = json::readString(entry, textKey);
   }
   return text;
}

// The games split the text in lines for their own screens.
std::string joinLines(std::string text)
{
   std::replace(text.begin(), text.end(), '\n', ' ');
   return text;
}

// The entries are sorted by game, so the last one in each language is the most recent.
void readPokedexEntry(json_t *entries, PokemonDetail &detail)
{
   size_t entryIndex;
   json_t *entry;
   json_array_foreach(entries, entryIndex, entry) {
      std::string *entryText = selectLanguage(entry, detail.entryText);
      std::string *entryGame = selectLanguage(entry, detail.entryGame);
      if (!entryText || !entryGame) continue;
      *entryText = joinLines(json::readString(entry, "flavor_text"));
      *entryGame = json::readString(json_object_get(entry, "version"), "name");
   }
}

void readAbilities(json_t *abilities, PokemonDetail &detail)
{
   size_t abilityIndex;
   json_t *abilityJson;
   json_array_foreach(abilities, abilityIndex, abilityJson) {
      PokemonAbility ability;
      ability.identifier = json::readString(json_object_get(abilityJson, "ability"), "name");
      ability.slot = json::readInteger(abilityJson, "slot");
      ability.isHidden = json::readBoolean(abilityJson, "is_hidden");
      detail.abilities.push_back(std::move(ability));
   }
}

std::string pictureUrl(const char *folder, int pokeApiNumber)
{
   return std::string(kPicturesUrl) + folder + std::to_string(pokeApiNumber) + ".png";
}

} // namespace

std::string pokemonUrl(const std::string &pokeApiName)
{
   return std::string(kApiUrl) + "pokemon/" + pokeApiName + "/";
}

std::string abilityUrl(const std::string &identifier)
{
   return std::string(kApiUrl) + "ability/" + identifier + "/";
}

std::string iconUrl(int pokeApiNumber)
{
   return pictureUrl("", pokeApiNumber);
}

std::string modelUrl(int pokeApiNumber)
{
   return pictureUrl(kModelsFolder, pokeApiNumber);
}

std::string shinyModelUrl(int pokeApiNumber)
{
   return pictureUrl(kShinyModelsFolder, pokeApiNumber);
}

bool readPokemon(std::string responseBody, PokemonDetail &detail, std::string &speciesUrl)
{
   removeMoves(responseBody);
   const json::ValuePointer root = json::parse(responseBody);
   json_t *stats = json_object_get(root.get(), "stats");
   if (json_array_size(stats) != kStatCount) return false;

   for (int statIndex = 0; statIndex < kStatCount; ++statIndex) {
      detail.stats[statIndex] = json::readInteger(json_array_get(stats, statIndex), "base_stat");
   }
   detail.heightDecimeters = json::readInteger(root.get(), "height");
   detail.weightHectograms = json::readInteger(root.get(), "weight");
   readAbilities(json_object_get(root.get(), "abilities"), detail);
   speciesUrl = json::readString(json_object_get(root.get(), "species"), "url");
   return !speciesUrl.empty();
}

bool readSpecies(const std::string &responseBody, PokemonDetail &detail)
{
   const json::ValuePointer root = json::parse(responseBody);
   detail.name = readTexts(json_object_get(root.get(), "names"), "name");
   detail.genus = readTexts(json_object_get(root.get(), "genera"), "genus");
   readPokedexEntry(json_object_get(root.get(), "flavor_text_entries"), detail);
   return !detail.name.english.empty();
}

bool readAbilityName(const std::string &responseBody, LocalizedText &name)
{
   const json::ValuePointer root = json::parse(responseBody);
   name = readTexts(json_object_get(root.get(), "names"), "name");
   return !name.english.empty();
}

} // namespace api
