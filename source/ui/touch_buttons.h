#pragma once

#include <optional>
#include <string>
#include <vector>

#include "gfx/renderer.h"
#include "input/gamepad.h"
#include "localization/language.h"
#include "ui/theme.h"

namespace ui {

// What a button does: "X: Filtros"
struct Control {
   localization::ButtonText label;
   // Only the ones that can also be touched on the screen have it.
   std::optional<input::Action> action;
};

// The controls written on the screen. Touching one is the same as pressing its button.
class TouchButtons {
public:
   explicit TouchButtons(gfx::Renderer &targetRenderer);

   // Presses the button that was tapped. Call it before anything else uses the gamepad.
   void update(input::Gamepad &gamepad);

   // The names of the buttons that are drawn from now on.
   void useLayout(input::ButtonLayout newLayout);

   // Forgets the ones that were drawn before, which cannot be touched any more.
   void clear();

   // Draws the controls one after the other, centered vertically in the area. The ones that can be
   // touched look like buttons, except on the TV. Returns the drawn width.
   float draw(const std::vector<Control> &controls, localization::Language language,
              const SDL_FRect &area, gfx::TextAlignment alignment,
              SDL_Color textColor = kTextColor);

   // With the names of the buttons of the last controller used.
   const char *labelOf(const Control &control, localization::Language language) const;

private:
   struct Button {
      SDL_FRect touchArea;
      input::Action action;
   };

   bool isButton(const Control &control) const;
   float widthOf(const Control &control, localization::Language language);
   void drawControl(const Control &control, localization::Language language,
                    const SDL_FRect &area, SDL_Color textColor);
   void drawBackground(const SDL_FRect &area, SDL_Color color);

   gfx::Renderer &renderer;
   gfx::TexturePointer roundEnd;
   input::ButtonLayout layout = input::ButtonLayout::Gamepad;
   std::vector<Button> buttons;
   std::optional<input::Action> touchedAction;
};

} // namespace ui
