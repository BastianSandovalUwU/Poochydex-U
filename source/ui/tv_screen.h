#pragma once

#include <optional>
#include <string>

#include "api/detail_loader.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "ui/detail_view.h"
#include "ui/pokemon_pictures.h"
#include "ui/pokemon_selection.h"
#include "ui/settings.h"
#include "ui/touch_buttons.h"

namespace ui {

// The own picture of the TV: the detail of the Pokemon that is selected on the GamePad.
class TvScreen {
public:
   TvScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
            const Settings &userSettings, api::DetailLoader &pokemonDetailLoader,
            const PokemonSelection &pokemonSelection);

   // While the GamePad has the list. The Pokemon changes when the selection stops for a moment:
   // otherwise it would load all the ones that the list goes through.
   void followList(const input::Gamepad &gamepad, float elapsedSeconds);

   // While the GamePad has the detail, whose screen already loads it.
   void followDetail();

   // The same as on the GamePad.
   void choosePicture(PictureKind chosenKind);

   void useLayout(input::ButtonLayout layout);

   void close();

   // False until there is a Pokemon to show.
   bool isOpen() const;

   void draw();

private:
   bool showSelected();

   api::DetailLoader &detailLoader;
   const PokemonSelection &selection;
   TouchButtons buttons;
   DetailView view;

   // A copy, because the list can be replaced.
   std::optional<api::PokemonSummary> shownPokemon;
   std::string shownPosition;
   PictureKind pictureKind = PictureKind::Home;
   std::string lastSelectedName;
   float restSeconds = 0;
};

} // namespace ui
