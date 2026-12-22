#pragma once

#include <string>
#include <vector>

#include "localization/language.h"

namespace api {

constexpr const char *kPokemonListUrl = "https://poochy-dex-api-node-js.vercel.app/api/pokemon";

struct PokemonSummary {
   int number = 0;
   int generationId = 0;
   localization::LocalizedText name;
   std::string type;
   std::string type2;
   std::string iconUrl;
   std::string homeUrl;
   std::string homeShinyUrl;
};

// Returns an empty list when the JSON does not have the expected shape.
std::vector<PokemonSummary> parsePokemonList(const std::string &responseBody);

} // namespace api
