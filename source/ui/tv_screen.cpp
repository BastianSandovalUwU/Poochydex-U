#include "tv_screen.h"

#include <algorithm>
#include <iterator>

#include "localization/texts.h"
#include "ui/screen_bars.h"

namespace ui {

namespace {

constexpr float kNeededRestSeconds = 0.25f;

constexpr input::Action kListMovements[] = {
   input::Action::MoveUp,    input::Action::MoveDown,     input::Action::MoveLeft,
   input::Action::MoveRight, input::Action::PreviousPage, input::Action::NextPage,
};

const std::vector<Control> kControls = {
   {texts::controls::kListOnTv, input::Action::ToggleTv},
};

bool isMovingList(const input::Gamepad &gamepad)
{
   return std::any_of(std::begin(kListMovements), std::end(kListMovements),
                      [&gamepad](input::Action action) { return gamepad.isHeld(action); });
}

} // namespace

TvScreen::TvScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                   const Settings &userSettings, api::DetailLoader &pokemonDetailLoader,
                   const PokemonSelection &pokemonSelection)
   : detailLoader(pokemonDetailLoader),
     selection(pokemonSelection),
     buttons(targetRenderer),
     view(targetRenderer, imageLoader, buttons, userSettings, pokemonDetailLoader)
{
}

void TvScreen::followList(const input::Gamepad &gamepad, float elapsedSeconds)
{
   if (selection.isEmpty()) return;

   // A button that is held takes a while to repeat its movement.
   const std::string &selectedName = selection.selected().pokeApiName;
   const bool isResting = selectedName == lastSelectedName && !isMovingList(gamepad);
   restSeconds = isResting ? restSeconds + elapsedSeconds : 0;
   lastSelectedName = selectedName;
   const bool hasRested = !isOpen() || restSeconds >= kNeededRestSeconds;
   if (hasRested && showSelected()) detailLoader.request({selectedName});

   const bool canRetry = detailLoader.failure(shownPokemon->pokeApiName).has_value();
   if (canRetry && gamepad.isPressed(input::Action::Retry)) detailLoader.retry();
}

void TvScreen::followDetail()
{
   showSelected();
}

void TvScreen::choosePicture(PictureKind chosenKind)
{
   pictureKind = chosenKind;
}

// Returns true when the Pokemon is a different one.
bool TvScreen::showSelected()
{
   const api::PokemonSummary &selectedPokemon = selection.selected();
   shownPosition = positionOf(selection);
   if (isOpen() && shownPokemon->pokeApiName == selectedPokemon.pokeApiName) return false;
   shownPokemon = selectedPokemon;
   return true;
}

void TvScreen::useLayout(input::ButtonLayout layout)
{
   buttons.useLayout(layout);
}

void TvScreen::close()
{
   shownPokemon.reset();
}

bool TvScreen::isOpen() const
{
   return shownPokemon.has_value();
}

void TvScreen::draw()
{
   buttons.clear();
   view.draw(*shownPokemon, shownPosition, pictureKind, kControls);
}

} // namespace ui
