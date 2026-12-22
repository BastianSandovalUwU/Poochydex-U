#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

#include <SDL.h>
#include <SDL_ttf.h>
#include <coreinit/time.h>

#include "gfx/pointers.h"

namespace gfx {

// The console scales the pictures to the resolution of the TV and to the 854x480 of the GamePad.
constexpr int kScreenWidth = 1280;
constexpr int kScreenHeight = 720;

constexpr SDL_Color kWhite = {255, 255, 255, 255};
constexpr SDL_Color kBlack = {0, 0, 0, 255};

enum class FontSize {
   Tiny,
   Small,
   Medium,
   Large,
};

enum class TextAlignment {
   Left,
   Center,
   Right,
};

enum class Screen {
   // The TV repeats its picture, unless it has its own one.
   Gamepad,
   Tv,
};

// Shows what the renderers have drawn. On every frame, the one of the TV has to end after the one
// of the GamePad, because the last picture that reaches the TV is the one that stays.
void swapScreens();

// Owns the window of a screen and draws on it. The textures of a renderer do not work in another
// one. Only the main thread may use it.
class Renderer {
public:
   explicit Renderer(Screen targetScreen);
   ~Renderer();
   Renderer(const Renderer &) = delete;
   Renderer &operator=(const Renderer &) = delete;

   // On failure, SDL_GetError() has the reason.
   bool initialize();

   Screen screen() const;

   // False while the HOME menu is open. SDL discards texture uploads during that time, so
   // nothing should be drawn or created until it is visible again.
   bool isVisible() const;

   void beginFrame(SDL_Color backgroundColor);
   void endFrame();

   // Shows what the last frame had, without drawing it again. It is lost while not visible.
   void repeatFrame();

   // Keeps what is drawn from now on inside the area.
   void setClipArea(const SDL_Rect &area);
   void clearClipArea();

   void fillRect(const SDL_FRect &area, SDL_Color color);
   void drawTexture(SDL_Texture *texture, const SDL_FRect &area, SDL_Color tint = kWhite);
   void drawRotatedTexture(SDL_Texture *texture, const SDL_FRect &area, float degrees);

   // Centered vertically in the area. Text that does not fit is shortened with "...". When a frame
   // has too many new texts, the last ones are left for the next frames. Returns the drawn width.
   float drawText(const std::string &text, const SDL_FRect &area, FontSize fontSize,
                  SDL_Color color, TextAlignment alignment = TextAlignment::Left);

   // The width of the text when it is drawn in an area as wide as the screen, or zero when it was
   // left for the next frames.
   float measureText(const std::string &text, FontSize fontSize);

   // Starts at the top of the area and takes as many lines as it needs. When it does
   // not fit in the area, it is drawn with a smaller font.
   void drawParagraph(const std::string &text, const SDL_FRect &area, FontSize fontSize,
                      SDL_Color color, TextAlignment alignment = TextAlignment::Left);

   TexturePointer createTexture(SDL_Surface *surface);

   // White, so that it can be drawn with any tint.
   TexturePointer createRoundedRect(int width, int height, float radius);

private:
   struct TextLayout {
      FontSize fontSize;
      int maximumWidth;
      // Zero for texts of a single line.
      int paragraphHeight;
      TextAlignment paragraphAlignment = TextAlignment::Left;
   };

   struct CachedText {
      TexturePointer texture;
      int width = 0;
      int height = 0;
      uint32_t lastUsedFrame = 0;
   };

   bool openFonts();
   TTF_Font *fontFor(FontSize fontSize) const;
   std::string shortenToFit(TTF_Font *font, const std::string &text, int maximumWidth) const;
   SurfacePointer renderLine(const std::string &text, const TextLayout &layout) const;
   SurfacePointer renderParagraph(const std::string &text, const TextLayout &layout) const;
   CachedText renderText(const std::string &text, const TextLayout &layout);
   const CachedText *findOrRenderText(const std::string &text, const TextLayout &layout);
   void discardUnusedTexts();

   static constexpr int kFontCount = 4;

   const Screen ownScreen;
   SDL_Window *window = nullptr;
   SDL_Renderer *renderer = nullptr;
   TTF_Font *fonts[kFontCount] = {};
   std::unordered_map<std::string, CachedText> textCache;
   OSTime textPreparationTime = 0;
   uint32_t currentFrame = 0;
};

} // namespace gfx
