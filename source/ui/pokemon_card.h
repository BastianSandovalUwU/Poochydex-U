#pragma once

#include "api/poochydex_api.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "ui/type_badge.h"

namespace ui {

// Card of the list, shaped like a Poke Ball: number, icon, name and types.
class PokemonCard {
public:
   static constexpr int kWidth = 156;
   static constexpr int kHeight = 190;

   PokemonCard(gfx::Renderer &targetRenderer, gfx::TextureLoader &iconLoader);

   void draw(const api::PokemonSummary &pokemon, float left, float top, bool isSelected);

private:
   void drawIcon(const std::string &iconUrl, float left, float top, bool isSelected);
   void drawTypes(const api::PokemonSummary &pokemon, float left, float top);

   gfx::Renderer &renderer;
   gfx::TextureLoader &textureLoader;
   TypeBadge typeBadge;
   gfx::TexturePointer background;
   gfx::TexturePointer selectedBackground;
};

} // namespace ui
