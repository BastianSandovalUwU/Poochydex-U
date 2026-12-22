#pragma once

#include <string>

#include "api/pokemon_detail.h"

// Requests to https://pokeapi.co. Pokemon are asked for by number, because some of the names in the
// PoochyDex API ("frillish") are different there ("frillish-male").
namespace api {

std::string pokemonUrl(int number);
std::string speciesUrl(int number);
std::string abilityUrl(const std::string &identifier);

// Picture of the shiny version, in the same style as homeUrl.
std::string shinyModelUrl(int number);

// Each one adds to the detail what its response has, and returns false when the response does not
// have the expected shape. The abilities only get their identifier: readAbilityName has the name.
bool readPokemon(std::string responseBody, PokemonDetail &detail);
bool readSpecies(const std::string &responseBody, PokemonDetail &detail);
bool readAbilityName(const std::string &responseBody, LocalizedText &name);

} // namespace api
