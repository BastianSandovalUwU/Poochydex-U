#pragma once

#include <cstdint>
#include <optional>

#include "input/actions.h"
#include "input/touch_screen.h"
#include "input/wireless_controllers.h"

namespace input {

// The buttons of the GamePad and of the wireless controllers, and the touch panel.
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

   // The one of the last controller that was used, for the names of the buttons on the screen.
   ButtonLayout buttonLayout() const;

   const TouchScreen &touchScreen() const;
   void discardTouch();

private:
   struct ActionState {
      bool isPressed = false;
      bool isRepeated = false;
      bool isHeld = false;
      uint64_t nextRepeatMilliseconds = 0;
   };

   void updateStates(const ActionSet &pressedActions, const ActionSet &heldActions);
   ActionState &stateOf(Action action);
   const ActionState &stateOf(Action action) const;

   ActionState states[static_cast<int>(Action::Count)];
   WirelessControllers wirelessControllers;
   ButtonLayout lastLayout = ButtonLayout::Gamepad;
   uint32_t heldButtons = 0;
   std::optional<SDL_FPoint> touchedPoint;
   TouchScreen touches;
};

} // namespace input
