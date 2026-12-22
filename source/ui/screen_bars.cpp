#include "screen_bars.h"

#include "ui/theme.h"

namespace ui {

void drawHeaderBar(gfx::Renderer &renderer, const PokemonSelection &selection)
{
   renderer.fillRect({0, 0, gfx::kScreenWidth, kHeaderHeight}, kPanelColor);

   const std::string position =
      std::to_string(selection.index() + 1) + " / " + std::to_string(selection.count());
   renderer.drawText(position, kHeaderContentArea, gfx::FontSize::Medium, kTextColor,
                     gfx::TextAlignment::Right);
}

void drawFooterBar(gfx::Renderer &renderer, const char *controls)
{
   renderer.fillRect({0, kFooterTop, gfx::kScreenWidth, kFooterHeight}, kPanelColor);
   renderer.drawText(controls, kFooterContentArea, gfx::FontSize::Small, kSecondaryTextColor,
                     gfx::TextAlignment::Right);
}

} // namespace ui
