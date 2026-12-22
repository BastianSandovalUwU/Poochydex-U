#pragma once

#include <cstdint>
#include <optional>

#include "input/touch_screen.h"

namespace input {

enum class Action {
   MoveUp,
   MoveDown,
   MoveLeft,
   MoveRight,
   PreviousPage,
   NextPage,
   PreviousPokemon,
   NextPokemon,
   Open,
   Back,
   ToggleShiny,
   ToggleLanguage,
   ToggleTv,
   Retry,
   OpenFilters,
   MarkFilter,
   ClearFilters,
   Count,
};

class Gamepad {
public:
   // Call it once per frame, before asking for actions.
   void update(float elapsedSeconds);

   // True on the frame the button goes down.
   bool isPressed(Action action) const;

   // Also true at regular intervals while the button is held.
   bool isPressedOrRepeated(Action action) const;

   // True on every frame until the button goes up.
   bool isHeld(Action action) const;

   // As if its button went down on this frame, for what is touched on the screen.
   void press(Action action);

   const TouchScreen &touchScreen() const;
   void discardTouch();

private:
   struct ActionState {
      bool isPressed = false;
      bool isRepeated = false;
      bool isHeld = false;
      uint64_t nextRepeatMilliseconds = 0;
   };

   ActionState &stateOf(Action action);
   const ActionState &stateOf(Action action) const;

   ActionState states[static_cast<int>(Action::Count)];
   uint32_t heldButtons = 0;
   std::optional<SDL_FPoint> touchedPoint;
   TouchScreen touches;
};

} // namespace input
