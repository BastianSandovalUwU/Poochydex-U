#include <string>

#include <SDL.h>
#include <SDL_image.h>
#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <whb/log.h>
#include <whb/log_console.h>
#include <whb/proc.h>

#include "cache/sd_cache.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "net/http.h"
#include "net/network.h"
#include "ui/app.h"
#include "ui/theme.h"

namespace {

constexpr int kConsoleFrameMilliseconds = 16;
constexpr float kMillisecondsPerSecond = 1000.0f;

constexpr int kGamepadImageWorkers = 4;
// The TV only has one Pokemon: its icon, and the model that replaces it.
constexpr int kTvImageWorkers = 2;

// When the GamePad takes longer, the picture of the TV does not fit in the same frame.
constexpr uint64_t kGamepadMilliseconds = 8;
constexpr int kMaximumRepeatedFrames = 30;

void discardSdlEvents()
{
   SDL_Event event;
   while (SDL_PollEvent(&event)) {}
}

// The picture of the TV is almost always still. When there is no time to draw it, the last one is
// repeated, so that the list of the GamePad keeps moving smoothly.
class TvFrames {
public:
   TvFrames(ui::App &mainApp, gfx::Renderer &tvRenderer, gfx::TextureLoader &tvTextures)
      : app(mainApp), renderer(tvRenderer), textures(tvTextures)
   {
   }

   void show(bool hasTimeLeft)
   {
      if (!app.hasTvPicture()) {
         forgetLast();
      } else if (hasTimeLeft || repeatedFrames >= kMaximumRepeatedFrames) {
         renderer.beginFrame(ui::kBackgroundColor);
         app.drawTv();
         renderer.endFrame();
         repeatedFrames = 0;
      } else {
         renderer.repeatFrame();
         ++repeatedFrames;
      }
   }

   // The images are only asked for while drawing.
   void updateTextures()
   {
      if (repeatedFrames == 0 || !app.hasTvPicture()) textures.update();
   }

   // The next picture will be drawn, even when there is no time left.
   void forgetLast()
   {
      repeatedFrames = kMaximumRepeatedFrames;
   }

private:
   ui::App &app;
   gfx::Renderer &renderer;
   gfx::TextureLoader &textures;
   int repeatedFrames = kMaximumRepeatedFrames;
};

void runMainLoop(gfx::Renderer &gamepadRenderer, gfx::Renderer &tvRenderer)
{
   gfx::TextureLoader gamepadTextures(gamepadRenderer, kGamepadImageWorkers);
   gfx::TextureLoader tvTextures(tvRenderer, kTvImageWorkers);
   ui::App app(gamepadRenderer, gamepadTextures, tvRenderer, tvTextures);
   TvFrames tvFrames(app, tvRenderer, tvTextures);
   input::Gamepad gamepad;

   uint64_t previousMilliseconds = SDL_GetTicks64();
   while (WHBProcIsRunning()) {
      discardSdlEvents();
      const bool isVisible = gamepadRenderer.isVisible();
      app.setSoundPaused(!isVisible);
      if (!isVisible) {
         tvFrames.forgetLast();
         continue;
      }

      const uint64_t currentMilliseconds = SDL_GetTicks64();
      const float elapsedSeconds =
         (currentMilliseconds - previousMilliseconds) / kMillisecondsPerSecond;
      previousMilliseconds = currentMilliseconds;

      gamepad.update(elapsedSeconds);
      app.update(gamepad, elapsedSeconds);

      gamepadRenderer.beginFrame(ui::kBackgroundColor);
      app.draw();
      const uint64_t gamepadMilliseconds = SDL_GetTicks64() - currentMilliseconds;
      gamepadRenderer.endFrame();
      tvFrames.show(gamepadMilliseconds < kGamepadMilliseconds);
      gfx::swapScreens();
      gamepadTextures.update();
      tvFrames.updateTextures();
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
   gfx::Renderer gamepadRenderer(gfx::Screen::Gamepad);
   gfx::Renderer tvRenderer(gfx::Screen::Tv);
   if (!gamepadRenderer.initialize() || !tvRenderer.initialize()) return SDL_GetError();

   // IMG_Init is not thread-safe: it has to finish before any texture loader starts decoding.
   IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
   runMainLoop(gamepadRenderer, tvRenderer);
   IMG_Quit();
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
