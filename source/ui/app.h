#pragma once

#include "api/detail_loader.h"
#include "api/pokemon_catalog.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "ui/detail_screen.h"
#include "ui/filter_panel.h"
#include "ui/list_screen.h"
#include "ui/pokemon_selection.h"
#include "ui/settings.h"

namespace ui {

// Has all the screens and decides which one is open.
class App {
public:
   App(gfx::Renderer &renderer, gfx::TextureLoader &textureLoader);

   void update(const input::Gamepad &gamepad, float elapsedSeconds);
   void draw();

private:
   enum class View {
      List,
      Filters,
      Detail,
   };

   void updateList(const input::Gamepad &gamepad, float elapsedSeconds);
   void updateFilters(const input::Gamepad &gamepad);
   void updateDetail(const input::Gamepad &gamepad);

   Settings settings;
   api::PokemonCatalog catalog;
   api::DetailLoader detailLoader;
   PokemonSelection selection;
   ListScreen listScreen;
   FilterPanel filterPanel;
   DetailScreen detailScreen;
   View openView = View::List;
};

} // namespace ui
