#pragma once

#include <array>
#include <optional>

#include <padscore/kpad.h>

#include "input/actions.h"

namespace input {

// The Wiimote, alone or with a Nunchuk or a Classic Controller, and the Pro Controller. All of
// them can be used at the same time, and they can arrive or leave at any moment.
class WirelessControllers {
public:
   WirelessControllers();
   ~WirelessControllers();
   WirelessControllers(const WirelessControllers &) = delete;
   WirelessControllers &operator=(const WirelessControllers &) = delete;

   // Call it once per frame.
   void update();

   // The ones whose button went down on this frame.
   ActionSet pressedActions() const;
   ActionSet heldActions() const;

   // Empty when no button went down on this frame.
   std::optional<ButtonLayout> pressedLayout() const;

private:
   static constexpr int kChannelCount = 4;

   struct Buttons {
      ActionSet held;
      ActionSet pressed;

      void update(const ActionSet &nowHeld);
   };

   struct Controller {
      bool isConnected = false;
      uint32_t wiimoteButtons = 0;
      bool isPaging = false;
      Buttons wiimote;
      Buttons extension;
      ButtonLayout extensionLayout = ButtonLayout::Wiimote;
   };

   static void readController(const KPADStatus &status, Controller &controller);

   std::array<Controller, kChannelCount> controllers;
};

} // namespace input
