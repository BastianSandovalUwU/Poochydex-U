#include "poochydex_api.h"

#include "api/json.h"
#include "api/pokeapi.h"
#include "localization/names.h"

namespace api {

namespace {

PokemonSummary readPokemon(json_t *pokemonJson)
{
   PokemonSummary pokemon;
   pokemon.number = json::readInteger(pokemonJson, "number");
   pokemon.generationId = json::readInteger(pokemonJson, "generationId");
   pokemon.name = localization::pokemonName(json::readString(pokemonJson, "name"));
   pokemon.type = json::readString(pokemonJson, "type");
   pokemon.type2 = json::readString(pokemonJson, "type2");

   json_t *sprites = json_object_get(pokemonJson, "sprites");
   pokemon.iconUrl = json::readString(sprites, "iconUrl");
   pokemon.homeUrl = json::readString(sprites, "homeUrl");
   pokemon.homeShinyUrl = json::readString(sprites, "homeShinyUrl");
   // The PoochyDex API only has the shiny models of the first four generations.
   if (pokemon.homeShinyUrl.empty()) pokemon.homeShinyUrl = shinyModelUrl(pokemon.number);
   return pokemon;
}

} // namespace

std::vector<PokemonSummary> parsePokemonList(const std::string &responseBody)
{
   std::vector<PokemonSummary> pokemonList;
   const json::ValuePointer root = json::parse(responseBody);
   json_t *pokemonArray = json_object_get(root.get(), "data");
   pokemonList.reserve(json_array_size(pokemonArray));

   size_t pokemonIndex;
   json_t *pokemonJson;
   json_array_foreach(pokemonArray, pokemonIndex, pokemonJson) {
      PokemonSummary pokemon = readPokemon(pokemonJson);
      if (!pokemon.name.english.empty()) pokemonList.push_back(std::move(pokemon));
   }
   return pokemonList;
}

} // namespace api
