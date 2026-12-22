#pragma once

#include <vector>

#include "api/pokemon_catalog.h"
#include "api/poochydex_api.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "ui/loading_spinner.h"
#include "ui/pokemon_card.h"

namespace ui {

// Grid with every Pokemon, browsed with the GamePad.
class ListScreen {
public:
   ListScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &iconLoader,
              api::PokemonCatalog &pokemonCatalog);

   void update(const input::Gamepad &gamepad, float elapsedSeconds);
   void draw();

private:
   void handleNavigation(const input::Gamepad &gamepad);
   void select(int pokemonIndex);
   void movePage(int pageCount);
   void animateScroll(float elapsedSeconds);

   int rowCount() const;
   int selectedRow() const;
   int lastFirstVisibleRow() const;

   void drawEmptyState();
   void drawGrid();
   void drawRow(int row, float top);
   void requestIcons(int row);
   void drawScrollBar();
   void drawHeader();
   void drawFooter();

   gfx::Renderer &renderer;
   gfx::TextureLoader &textureLoader;
   api::PokemonCatalog &catalog;
   PokemonCard pokemonCard;
   LoadingSpinner loadingSpinner;

   std::vector<api::PokemonSummary> pokemonList;
   int selectedIndex = 0;
   int firstVisibleRow = 0;
   float scrollOffset = 0;
};

} // namespace ui
