#pragma once

#include <cstdint>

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
   Retry,
   OpenFilters,
   MarkFilter,
   ClearFilters,
   Count,
};

class Gamepad {
public:
   // Call it once per frame, before asking for actions.
   void update();

   // True on the frame the button goes down.
   bool isPressed(Action action) const;

   // Also true at regular intervals while the button is held.
   bool isPressedOrRepeated(Action action) const;

private:
   struct ActionState {
      bool isPressed = false;
      bool isRepeated = false;
      uint64_t nextRepeatMilliseconds = 0;
   };

   ActionState &stateOf(Action action);
   const ActionState &stateOf(Action action) const;

   ActionState states[static_cast<int>(Action::Count)];
   uint32_t heldButtons = 0;
};

} // namespace input
