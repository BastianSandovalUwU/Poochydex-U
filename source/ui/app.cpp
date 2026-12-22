#include "app.h"

namespace ui {

App::App(gfx::Renderer &renderer, gfx::TextureLoader &textureLoader)
   : listScreen(renderer, textureLoader, settings, catalog, selection),
     detailScreen(renderer, textureLoader, settings, detailLoader, selection)
{
   catalog.startLoading();
}

void App::update(const input::Gamepad &gamepad, float elapsedSeconds)
{
   std::vector<api::PokemonSummary> newList;
   if (catalog.takeNewList(newList)) selection.replaceList(std::move(newList));

   if (gamepad.isPressed(input::Action::ToggleLanguage)) settings.toggleLanguage();
   if (isDetailOpen) {
      updateDetail(gamepad);
   } else {
      updateList(gamepad, elapsedSeconds);
   }
}

void App::updateList(const input::Gamepad &gamepad, float elapsedSeconds)
{
   listScreen.update(gamepad, elapsedSeconds);
   if (selection.isEmpty() || !gamepad.isPressed(input::Action::Open)) return;

   isDetailOpen = true;
   detailScreen.open();
}

void App::updateDetail(const input::Gamepad &gamepad)
{
   if (!gamepad.isPressed(input::Action::Back)) {
      detailScreen.update(gamepad);
      return;
   }
   isDetailOpen = false;
   listScreen.open();
}

void App::draw()
{
   if (isDetailOpen) {
      detailScreen.draw();
   } else {
      listScreen.draw();
   }
}

} // namespace ui
