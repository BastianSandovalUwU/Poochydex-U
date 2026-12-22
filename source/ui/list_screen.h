#pragma once

#include "api/pokemon_catalog.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "ui/loading_spinner.h"
#include "ui/pokemon_card.h"
#include "ui/pokemon_selection.h"
#include "ui/settings.h"

namespace ui {

// Grid with every Pokemon, browsed with the GamePad.
class ListScreen {
public:
   ListScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &iconLoader,
              const Settings &userSettings, api::PokemonCatalog &pokemonCatalog,
              PokemonSelection &pokemonSelection);

   // Shows the selected Pokemon at once, without the scroll animation.
   void open();

   void update(const input::Gamepad &gamepad, float elapsedSeconds);
   void draw();

private:
   void handleNavigation(const input::Gamepad &gamepad);
   void movePage(int pageCount);
   void followSelection();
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
   float drawStatus();
   void drawFooter();

   gfx::Renderer &renderer;
   gfx::TextureLoader &textureLoader;
   const Settings &settings;
   api::PokemonCatalog &catalog;
   PokemonSelection &selection;
   PokemonCard pokemonCard;
   LoadingSpinner loadingSpinner;

   int firstVisibleRow = 0;
   float scrollOffset = 0;
};

} // namespace ui
