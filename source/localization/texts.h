#pragma once

#include "localization/language.h"

// Everything the app writes on the screen, in both languages. The words are the ones of the web
// app. The names of Pokemon, types and games are in names.cpp, and the rest of the data comes
// translated from PokeAPI.
namespace texts {

using localization::Text;

// What each button of the GamePad does. The ones of the language and of the TV say what they
// change to.
namespace controls {

constexpr Text kOpen = {"A: Open", "A: Abrir"};
constexpr Text kFilters = {"X: Filters", "X: Filtros"};
constexpr Text kPage = {"L / R: Page", "L / R: Página"};
constexpr Text kMarkFilter = {"A: Select", "A: Marcar"};
constexpr Text kClearFilters = {"Y: Clear filters", "Y: Quitar filtros"};
constexpr Text kClose = {"B: Close", "B: Cerrar"};
constexpr Text kPrevious = {"ZL: Previous", "ZL: Anterior"};
constexpr Text kNext = {"ZR: Next", "ZR: Siguiente"};
constexpr Text kShiny = {"X: Shiny", "X: Shiny"};
constexpr Text kBack = {"B: Back", "B: Volver"};
constexpr Text kLanguage = {"+: Español", "+: English"};
constexpr Text kListOnTv = {"−: List on TV", "−: Lista en TV"};
constexpr Text kDetailOnTv = {"−: Detail on TV", "−: Detalle en TV"};
constexpr Text kExit = {"HOME: Exit", "HOME: Salir"};

} // namespace controls

constexpr Text kListTitle = {"Pokémon List", "Listado de Pokémon"};
constexpr Text kLoadingList = {"Loading...", "Cargando..."};
constexpr Text kUpdatingList = {"Updating...", "Actualizando..."};
constexpr Text kSavedList = {"Showing the saved list - Press Y to update",
                             "Mostrando la lista guardada - Pulsa Y para actualizar"};
constexpr Text kNoMatches = {"No Pokémon found that match the applied filters.",
                             "No hay Pokémon que coincidan con los filtros aplicados."};

constexpr Text kFilterTitle = {"Search Filters", "Filtros de búsqueda"};
constexpr Text kPokemon = {"Pokémon", "Pokémon"};
constexpr Text kGeneration = {"Generation", "Generación"};
constexpr Text kFormsNotLoaded = {"The forms could not be loaded",
                                  "No se pudieron cargar las formas"};

// In the order of api::FormGroup.
constexpr Text kFormFilters[] = {
   {"Alola Forms", "Formas Alola"},          {"Galar Forms", "Formas Galar"},
   {"Paldea Forms", "Formas Paldea"},        {"Hisui Forms", "Formas Hisui"},
   {"Gigantamax Forms", "Formas Gigamax"},   {"Mega Forms", "Formas Mega"}};
constexpr Text kFormLabels[] = {{"Alola", "Alola"},   {"Galar", "Galar"},
                                {"Paldea", "Paldea"}, {"Hisui", "Hisui"},
                                {"Gigantamax", "Gigamax"}, {"Mega", "Mega"}};

constexpr Text kShiny = {"Shiny", "Shiny"};
constexpr Text kLoadingShiny = {"Loading shiny...", "Cargando shiny..."};
constexpr Text kShinyNotAvailable = {"Shiny not available", "Shiny no disponible"};
constexpr Text kHeight = {"Height", "Altura"};
constexpr Text kWeight = {"Weight", "Peso"};
constexpr Text kAbility = {"Ability", "Habilidad"};
constexpr Text kHiddenAbility = {"Hidden ability", "Habilidad oculta"};
constexpr Text kPokedexEntry = {"Pokédex entry", "Descripción Pokédex"};

constexpr Text kStatNames[] = {{"HP", "PS"},            {"Attack", "Ataque"},
                               {"Defense", "Defensa"},  {"Sp. Atk", "At. esp"},
                               {"Sp. Def", "Def. esp"}, {"Speed", "Velocidad"}};
constexpr Text kStatTotal = {"Total", "Total"};

constexpr Text kNoConnection = {"No internet connection", "Sin conexión a internet"};
constexpr Text kRequestFailed = {"The download failed", "La descarga falló"};
constexpr Text kUnexpectedResponse = {"The server sent an unexpected response",
                                      "El servidor envió una respuesta inesperada"};
constexpr Text kRetry = {"Press Y to try again", "Pulsa Y para reintentar"};

} // namespace texts
