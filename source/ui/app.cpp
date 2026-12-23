#include "app.h"

namespace ui {

App::App(gfx::Renderer &gamepadRenderer, gfx::TextureLoader &gamepadTextures,
         gfx::Renderer &tvRenderer, gfx::TextureLoader &tvTextures)
   : touchButtons(gamepadRenderer),
     listScreen(gamepadRenderer, gamepadTextures, touchButtons, settings, catalog, selection),
     filterPanel(gamepadRenderer, touchButtons, settings, catalog, selection),
     detailScreen(gamepadRenderer, gamepadTextures, touchButtons, settings, detailLoader,
                  evolutionLoader, selection, speaker),
     tvScreen(tvRenderer, tvTextures, settings, detailLoader, selection)
{
   catalog.startLoading();
}

void App::update(input::Gamepad &gamepad, float elapsedSeconds)
{
   std::vector<api::PokemonSummary> newList;
   if (catalog.takeNewList(newList)) selection.replaceList(std::move(newList));

   touchButtons.update(gamepad);
   touchButtons.useLayout(gamepad.buttonLayout());
   tvScreen.useLayout(gamepad.buttonLayout());
   if (gamepad.isPressed(input::Action::ToggleLanguage)) settings.toggleLanguage();
   if (gamepad.isPressed(input::Action::ToggleTv)) settings.toggleTv();
   const View previousView = openView;
   switch (openView) {
   case View::List: updateList(gamepad, elapsedSeconds); break;
   case View::Filters: updateFilters(gamepad); break;
   case View::Detail: updateDetail(gamepad); break;
   }
   // A touch that began on one screen must not do anything on another one.
   if (openView != previousView) gamepad.discardTouch();
   speaker.setMusicOn(settings.isMusicOn());
   updateTv(gamepad, elapsedSeconds);
}

void App::updateList(input::Gamepad &gamepad, float elapsedSeconds)
{
   using input::Action;
   // The same button tries again after a failure.
   const bool isRetrying = listScreen.canRetry() && gamepad.isPressed(Action::Retry);
   if (gamepad.isPressed(Action::ToggleMusic) && !isRetrying) settings.toggleMusic();
   listScreen.update(gamepad, elapsedSeconds);
   if (selection.isLoaded() && gamepad.isPressed(Action::OpenFilters)) {
      openView = View::Filters;
   } else if (!selection.isEmpty() && gamepad.isPressed(Action::Open)) {
      openView = View::Detail;
      detailScreen.open();
   }
}

void App::updateFilters(input::Gamepad &gamepad)
{
   using input::Action;
   filterPanel.update(gamepad);
   // The list behind the panel follows the filter.
   listScreen.open();
   if (gamepad.isPressed(Action::Back) || gamepad.isPressed(Action::OpenFilters)) {
      openView = View::List;
   }
}

void App::updateDetail(input::Gamepad &gamepad)
{
   // A list that arrives while the detail is open can leave the filter without matches.
   const bool isLeaving =
      gamepad.isPressed(input::Action::Back) && !detailScreen.hasOpenPanel();
   if (!selection.isEmpty() && !isLeaving) {
      detailScreen.update(gamepad);
      return;
   }
   openView = View::List;
   detailScreen.close();
   selection.returnToList();
   listScreen.open();
}

void App::updateTv(const input::Gamepad &gamepad, float elapsedSeconds)
{
   tvScreen.choosePicture(detailScreen.chosenPicture());
   if (settings.isListOnTv()) {
      tvScreen.close();
   } else if (openView == View::Detail) {
      tvScreen.followDetail();
   } else {
      tvScreen.followList(gamepad, elapsedSeconds);
   }
}

void App::draw()
{
   touchButtons.clear();
   if (openView == View::Detail) {
      detailScreen.draw();
      return;
   }
   listScreen.draw();
   if (openView == View::Filters) filterPanel.draw();
}

void App::setSoundPaused(bool isPaused)
{
   speaker.setPaused(isPaused);
}

bool App::hasTvPicture() const
{
   return tvScreen.isOpen();
}

void App::drawTv()
{
   tvScreen.draw();
}

} // namespace ui
