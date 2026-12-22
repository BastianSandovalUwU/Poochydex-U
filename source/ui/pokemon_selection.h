#pragma once

#include <vector>

#include "api/poochydex_api.h"

namespace ui {

// The list of Pokemon and the selected one, shared by all the screens.
class PokemonSelection {
public:
   // The new list must have at least one Pokemon.
   void replaceList(std::vector<api::PokemonSummary> newList);

   // Beyond the ends of the list it selects the first or the last one.
   void select(int pokemonIndex);

   bool isEmpty() const;
   int count() const;
   int index() const;
   const api::PokemonSummary &at(int pokemonIndex) const;
   const api::PokemonSummary &selected() const;

   // Returns nullptr when the list ends before that distance from the selected one.
   const api::PokemonSummary *neighbor(int distance) const;

private:
   std::vector<api::PokemonSummary> pokemonList;
   int selectedIndex = 0;
};

} // namespace ui
