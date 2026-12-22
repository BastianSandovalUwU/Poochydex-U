#pragma once

#include "gfx/renderer.h"

namespace ui {

// Spinning Poke Ball, like the one in the web app.
class LoadingSpinner {
public:
   static constexpr int kSize = 96;

   explicit LoadingSpinner(gfx::Renderer &targetRenderer);

   void draw(float left, float top);

private:
   gfx::Renderer &renderer;
   gfx::TexturePointer pokeball;
};

} // namespace ui
