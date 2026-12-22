#pragma once

#include <string>

#include "gfx/renderer.h"

namespace ui {

// Colored label with the name of a Pokemon type.
class TypeBadge {
public:
   static constexpr int kWidth = 72;
   static constexpr int kHeight = 22;

   explicit TypeBadge(gfx::Renderer &targetRenderer);

   void draw(const std::string &type, float left, float top);

private:
   gfx::Renderer &renderer;
   gfx::TexturePointer background;
};

} // namespace ui
