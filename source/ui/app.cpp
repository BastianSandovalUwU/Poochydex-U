#include "app.h"

namespace ui {

App::App(gfx::Renderer &renderer, gfx::TextureLoader &textureLoader)
   : listScreen(renderer, textureLoader, settings, catalog, selection),
     filterPanel(renderer, settings, catalog, selection),
     detailScreen(renderer, textureLoader, settings, detailLoader, selection)
{
   catalog.startLoading();
}

void App::update(const input::Gamepad &gamepad, float elapsedSeconds)
{
   std::vector<api::PokemonSummary> newList;
   if (catalog.takeNewList(newList)) selection.replaceList(std::move(newList));

   if (gamepad.isPressed(input::Action::ToggleLanguage)) settings.toggleLanguage();
   switch (openView) {
   case View::List: updateList(gamepad, elapsedSeconds); break;
   case View::Filters: updateFilters(gamepad); break;
   case View::Detail: updateDetail(gamepad); break;
   }
}

void App::updateList(const input::Gamepad &gamepad, float elapsedSeconds)
{
   using input::Action;
   listScreen.update(gamepad, elapsedSeconds);
   if (selection.isLoaded() && gamepad.isPressed(Action::OpenFilters)) {
      openView = View::Filters;
   } else if (!selection.isEmpty() && gamepad.isPressed(Action::Open)) {
      openView = View::Detail;
      detailScreen.open();
   }
}

void App::updateFilters(const input::Gamepad &gamepad)
{
   using input::Action;
   filterPanel.update(gamepad);
   // The list behind the panel follows the filter.
   listScreen.open();
   if (gamepad.isPressed(Action::Back) || gamepad.isPressed(Action::OpenFilters)) {
      openView = View::List;
   }
}

void App::updateDetail(const input::Gamepad &gamepad)
{
   // A list that arrives while the detail is open can leave the filter without matches.
   if (!selection.isEmpty() && !gamepad.isPressed(input::Action::Back)) {
      detailScreen.update(gamepad);
      return;
   }
   openView = View::List;
   listScreen.open();
}

void App::draw()
{
   if (openView == View::Detail) {
      detailScreen.draw();
      return;
   }
   listScreen.draw();
   if (openView == View::Filters) filterPanel.draw();
}

} // namespace ui
