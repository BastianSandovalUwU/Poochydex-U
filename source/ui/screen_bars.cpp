#include "screen_bars.h"

#include "ui/theme.h"

namespace ui {

void drawHeaderBar(gfx::Renderer &renderer, const PokemonSelection &selection)
{
   renderer.fillRect({0, 0, gfx::kScreenWidth, kHeaderHeight}, kPanelColor);

   const int position = selection.isEmpty() ? 0 : selection.index() + 1;
   const std::string positionLabel =
      std::to_string(position) + " / " + std::to_string(selection.count());
   renderer.drawText(positionLabel, kHeaderContentArea, gfx::FontSize::Medium, kTextColor,
                     gfx::TextAlignment::Right);
}

void drawFooterBar(gfx::Renderer &renderer, TouchButtons &touchButtons,
                   const std::vector<Control> &controls, localization::Language language)
{
   renderer.fillRect({0, kFooterTop, gfx::kScreenWidth, kFooterHeight}, kPanelColor);
   touchButtons.draw(controls, language, kFooterContentArea, gfx::TextAlignment::Right);
}

} // namespace ui
