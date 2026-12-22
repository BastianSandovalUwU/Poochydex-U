#pragma once

#include <string>

#include "localization/language.h"

// Official names of what the data only has as identifiers.
namespace localization {

// "great-tusk" -> "Great Tusk" and "Colmilargo"
LocalizedText pokemonName(const std::string &identifier);

// "legends-za" -> "Legends: Z-A" or "Leyendas: Z-A"
std::string gameName(const std::string &identifier, Language language);

// The PoochyDex API has the types in English: "Fire" -> "Fire" or "Fuego"
std::string typeName(const std::string &type, Language language);

} // namespace localization
