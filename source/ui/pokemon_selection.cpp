#include "pokemon_selection.h"

#include <algorithm>

namespace ui {

void PokemonSelection::replaceList(std::vector<api::PokemonSummary> newList)
{
   pokemonList = std::move(newList);
   select(selectedIndex);
}

void PokemonSelection::select(int pokemonIndex)
{
   selectedIndex = std::clamp(pokemonIndex, 0, count() - 1);
}

bool PokemonSelection::isEmpty() const
{
   return pokemonList.empty();
}

int PokemonSelection::count() const
{
   return (int)pokemonList.size();
}

int PokemonSelection::index() const
{
   return selectedIndex;
}

const api::PokemonSummary &PokemonSelection::at(int pokemonIndex) const
{
   return pokemonList[pokemonIndex];
}

const api::PokemonSummary &PokemonSelection::selected() const
{
   return at(selectedIndex);
}

const api::PokemonSummary *PokemonSelection::neighbor(int distance) const
{
   const int neighborIndex = selectedIndex + distance;
   if (neighborIndex < 0 || neighborIndex >= count()) return nullptr;
   return &at(neighborIndex);
}

} // namespace ui
