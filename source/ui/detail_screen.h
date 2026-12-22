#pragma once

#include <cstdint>

#include "api/detail_loader.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "ui/detail_card.h"
#include "ui/loading_spinner.h"
#include "ui/pokemon_selection.h"
#include "ui/settings.h"
#include "ui/stats_table.h"
#include "ui/touch_buttons.h"

namespace ui {

// Everything about the selected Pokemon.
class DetailScreen {
public:
   DetailScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                TouchButtons &screenButtons, const Settings &userSettings,
                api::DetailLoader &pokemonDetailLoader, PokemonSelection &pokemonSelection);

   // Shows the selected Pokemon.
   void open();

   void update(input::Gamepad &gamepad);
   void draw();

private:
   void handleTouch(input::Gamepad &gamepad);
   void requestDetails();
   void preloadNeighborModels();
   void drawHeader(const api::PokemonDetail *detail);
   void drawPanels();
   void drawPendingState();
   void drawAbilities(const std::vector<api::PokemonAbility> &abilities);
   void drawEntry(const api::PokemonDetail &detail);

   gfx::Renderer &renderer;
   gfx::TextureLoader &textureLoader;
   TouchButtons &touchButtons;
   const Settings &settings;
   api::DetailLoader &detailLoader;
   PokemonSelection &selection;
   DetailCard detailCard;
   StatsTable statsTable;
   LoadingSpinner loadingSpinner;
   gfx::TexturePointer statsBackground;
   gfx::TexturePointer abilitiesBackground;
   gfx::TexturePointer entryBackground;

   std::string requestedName;
   uint64_t requestMilliseconds = 0;
   bool isShiny = false;
};

} // namespace ui
