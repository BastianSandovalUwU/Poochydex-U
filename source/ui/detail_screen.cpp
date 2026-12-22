#include "detail_screen.h"

#include "localization/texts.h"
#include "ui/screen_bars.h"

namespace ui {

namespace {

constexpr SDL_FRect kSwipeArea = {0, kHeaderHeight, gfx::kScreenWidth, kFooterTop - kHeaderHeight};

const std::vector<Control> kControls = {
   {texts::controls::kPrevious, input::Action::PreviousPokemon},
   {texts::controls::kNext, input::Action::NextPokemon},
   {texts::controls::kShiny, input::Action::ToggleShiny},
   {texts::controls::kLanguage, input::Action::ToggleLanguage},
   {texts::controls::kBack, input::Action::Back},
   {texts::controls::kExit, std::nullopt},
};

// The next one first, because it is the most likely to be opened.
constexpr int kPreloadedNeighbors[] = {1, -1};

} // namespace

DetailScreen::DetailScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                           TouchButtons &screenButtons, const Settings &userSettings,
                           api::DetailLoader &pokemonDetailLoader,
                           PokemonSelection &pokemonSelection)
   : textureLoader(imageLoader),
     detailLoader(pokemonDetailLoader),
     selection(pokemonSelection),
     view(targetRenderer, imageLoader, screenButtons, userSettings, pokemonDetailLoader)
{
}

void DetailScreen::open()
{
   hasShinyModel = false;
   requestDetails();
}

void DetailScreen::update(input::Gamepad &gamepad)
{
   using input::Action;
   handleTouch(gamepad);
   int distance = 0;
   if (gamepad.isPressedOrRepeated(Action::PreviousPokemon)) --distance;
   if (gamepad.isPressedOrRepeated(Action::NextPokemon)) ++distance;
   selection.select(selection.index() + distance);
   if (selection.selected().pokeApiName != requestedName) open();

   if (gamepad.isPressed(Action::ToggleShiny)) hasShinyModel = !hasShinyModel;
   const bool canRetry = detailLoader.failure(requestedName).has_value();
   if (canRetry && gamepad.isPressed(Action::Retry)) detailLoader.retry();
}

void DetailScreen::handleTouch(input::Gamepad &gamepad)
{
   using input::Action;
   const input::TouchScreen &touchScreen = gamepad.touchScreen();
   if (touchScreen.isSwipedRight(kSwipeArea)) gamepad.press(Action::PreviousPokemon);
   if (touchScreen.isSwipedLeft(kSwipeArea)) gamepad.press(Action::NextPokemon);
   if (touchScreen.isTapped(DetailView::kCardArea)) gamepad.press(Action::ToggleShiny);
}

void DetailScreen::requestDetails()
{
   requestedName = selection.selected().pokeApiName;

   std::vector<std::string> pokeApiNames = {requestedName};
   for (int distance : kPreloadedNeighbors) {
      const api::PokemonSummary *neighbor = selection.neighbor(distance);
      if (neighbor) pokeApiNames.push_back(neighbor->pokeApiName);
   }
   detailLoader.request(std::move(pokeApiNames));
}

// They wait for the model on screen, so that they do not slow down its download.
void DetailScreen::preloadNeighborModels()
{
   if (!textureLoader.find(selection.selected().homeUrl)) return;
   for (int distance : kPreloadedNeighbors) {
      const api::PokemonSummary *neighbor = selection.neighbor(distance);
      if (neighbor) textureLoader.find(neighbor->homeUrl);
   }
}

void DetailScreen::draw()
{
   view.draw(selection.selected(), positionOf(selection), hasShinyModel, kControls);
   preloadNeighborModels();
}

bool DetailScreen::isShiny() const
{
   return hasShinyModel;
}

} // namespace ui
