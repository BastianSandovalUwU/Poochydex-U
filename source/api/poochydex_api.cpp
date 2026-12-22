#include "poochydex_api.h"

#include <jansson.h>

namespace api {

namespace {

std::string readString(json_t *object, const char *key)
{
   const char *value = json_string_value(json_object_get(object, key));
   return value ? value : "";
}

int readInteger(json_t *object, const char *key)
{
   return (int)json_integer_value(json_object_get(object, key));
}

PokemonSummary parsePokemon(json_t *pokemonJson)
{
   PokemonSummary pokemon;
   pokemon.number = readInteger(pokemonJson, "number");
   pokemon.generationId = readInteger(pokemonJson, "generationId");
   pokemon.name = readString(pokemonJson, "name");
   pokemon.type = readString(pokemonJson, "type");
   pokemon.type2 = readString(pokemonJson, "type2");

   json_t *sprites = json_object_get(pokemonJson, "sprites");
   pokemon.iconUrl = readString(sprites, "iconUrl");
   pokemon.homeUrl = readString(sprites, "homeUrl");
   pokemon.homeShinyUrl = readString(sprites, "homeShinyUrl");
   return pokemon;
}

} // namespace

std::vector<PokemonSummary> parsePokemonList(const std::string &json)
{
   std::vector<PokemonSummary> pokemonList;
   json_t *root = json_loadb(json.data(), json.size(), 0, nullptr);
   json_t *pokemonArray = json_object_get(root, "data");
   pokemonList.reserve(json_array_size(pokemonArray));

   size_t pokemonIndex;
   json_t *pokemonJson;
   json_array_foreach(pokemonArray, pokemonIndex, pokemonJson) {
      PokemonSummary pokemon = parsePokemon(pokemonJson);
      if (!pokemon.name.empty()) pokemonList.push_back(std::move(pokemon));
   }

   json_decref(root);
   return pokemonList;
}

} // namespace api
