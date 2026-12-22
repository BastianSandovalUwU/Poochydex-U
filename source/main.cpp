#include <string>

#include <SDL.h>
#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <whb/log.h>
#include <whb/log_console.h>
#include <whb/proc.h>

#include "api/pokemon_catalog.h"
#include "cache/sd_cache.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "net/http.h"
#include "net/network.h"
#include "ui/list_screen.h"
#include "ui/theme.h"

namespace {

constexpr int kConsoleFrameMilliseconds = 16;
constexpr float kMillisecondsPerSecond = 1000.0f;

void discardSdlEvents()
{
   SDL_Event event;
   while (SDL_PollEvent(&event)) {}
}

void runMainLoop(gfx::Renderer &renderer)
{
   gfx::TextureLoader textureLoader(renderer);
   api::PokemonCatalog catalog;
   ui::ListScreen listScreen(renderer, textureLoader, catalog);
   input::Gamepad gamepad;
   catalog.startLoading();

   uint64_t previousMilliseconds = SDL_GetTicks64();
   while (WHBProcIsRunning()) {
      discardSdlEvents();
      if (!renderer.isVisible()) continue;

      const uint64_t currentMilliseconds = SDL_GetTicks64();
      const float elapsedSeconds =
         (currentMilliseconds - previousMilliseconds) / kMillisecondsPerSecond;
      previousMilliseconds = currentMilliseconds;

      gamepad.update();
      listScreen.update(gamepad, elapsedSeconds);

      renderer.beginFrame(ui::kBackgroundColor);
      listScreen.draw();
      renderer.endFrame();
      textureLoader.update();
   }

   http::requestAbort();
}

void showStartupError(const std::string &message)
{
   WHBLogConsoleInit();
   WHBLogPrintf("Poochydex U could not start: %s", message.c_str());
   WHBLogPrint("Press HOME to exit");
   while (WHBProcIsRunning()) {
      WHBLogConsoleDraw();
      OSSleepTicks(OSMillisecondsToTicks(kConsoleFrameMilliseconds));
   }
   WHBLogConsoleFree();
}

// Returns the reason when the graphics could not start, or an empty text otherwise.
std::string runWithGraphics()
{
   gfx::Renderer renderer;
   if (!renderer.initialize()) return SDL_GetError();
   runMainLoop(renderer);
   return "";
}

} // namespace

int main(int argc, char **argv)
{
   WHBProcInit();
   network::initialize();
   http::initialize();
   cache::initialize();

   // The console can only draw once SDL has released the screens.
   const std::string startupError = runWithGraphics();
   if (!startupError.empty()) showStartupError(startupError);

   http::shutdown();
   network::shutdown();
   WHBProcShutdown();
   return 0;
}
