#include "wireless_controllers.h"

namespace input {

namespace {

constexpr uint32_t kVerticalButtons = WPAD_BUTTON_UP | WPAD_BUTTON_DOWN;

constexpr ActionButtons kWiimoteButtons[] = {
   {Action::MoveLeft, WPAD_BUTTON_LEFT},
   {Action::MoveRight, WPAD_BUTTON_RIGHT},
   {Action::Open, WPAD_BUTTON_A},
   {Action::Back, WPAD_BUTTON_B},
   {Action::NextPicture, WPAD_BUTTON_1},
   {Action::ToggleLanguage, WPAD_BUTTON_PLUS},
   {Action::ToggleTv, WPAD_BUTTON_MINUS},
   {Action::ToggleForms, WPAD_BUTTON_2},
   {Action::ToggleMusic, WPAD_BUTTON_2},
   {Action::Retry, WPAD_BUTTON_2},
   {Action::OpenFilters, WPAD_BUTTON_1},
   {Action::MarkFilter, WPAD_BUTTON_A},
   {Action::ClearFilters, WPAD_BUTTON_2},
};

constexpr ActionButtons kWiimoteMovements[] = {
   {Action::MoveUp, WPAD_BUTTON_UP},
   {Action::PlayCry, WPAD_BUTTON_UP},
   {Action::MoveDown, WPAD_BUTTON_DOWN},
   {Action::ChooseGame, WPAD_BUTTON_DOWN},
};

// The same buttons while B is held.
constexpr ActionButtons kWiimotePages[] = {
   {Action::PreviousPage, WPAD_BUTTON_UP},
   {Action::NextPage, WPAD_BUTTON_DOWN},
};

constexpr ActionButtons kNunchukButtons[] = {
   {Action::PreviousPage, WPAD_NUNCHUK_BUTTON_C},
   {Action::NextPage, WPAD_NUNCHUK_BUTTON_Z},
   {Action::PreviousPokemon, WPAD_NUNCHUK_BUTTON_C},
   {Action::NextPokemon, WPAD_NUNCHUK_BUTTON_Z},
};

constexpr ActionButtons kClassicButtons[] = {
   {Action::MoveUp, WPAD_CLASSIC_BUTTON_UP},
   {Action::MoveDown, WPAD_CLASSIC_BUTTON_DOWN},
   {Action::MoveLeft, WPAD_CLASSIC_BUTTON_LEFT},
   {Action::MoveRight, WPAD_CLASSIC_BUTTON_RIGHT},
   {Action::PreviousPage, WPAD_CLASSIC_BUTTON_L},
   {Action::NextPage, WPAD_CLASSIC_BUTTON_R},
   {Action::PreviousPokemon, WPAD_CLASSIC_BUTTON_ZL},
   {Action::NextPokemon, WPAD_CLASSIC_BUTTON_ZR},
   {Action::Open, WPAD_CLASSIC_BUTTON_A},
   {Action::Back, WPAD_CLASSIC_BUTTON_B},
   {Action::NextPicture, WPAD_CLASSIC_BUTTON_X},
   {Action::ToggleLanguage, WPAD_CLASSIC_BUTTON_PLUS},
   {Action::ToggleTv, WPAD_CLASSIC_BUTTON_MINUS},
   {Action::ToggleForms, WPAD_CLASSIC_BUTTON_Y},
   {Action::ToggleMusic, WPAD_CLASSIC_BUTTON_Y},
   {Action::PlayCry, WPAD_CLASSIC_BUTTON_L},
   {Action::ChooseGame, WPAD_CLASSIC_BUTTON_DOWN},
   {Action::Retry, WPAD_CLASSIC_BUTTON_Y},
   {Action::OpenFilters, WPAD_CLASSIC_BUTTON_X},
   {Action::MarkFilter, WPAD_CLASSIC_BUTTON_A},
   {Action::ClearFilters, WPAD_CLASSIC_BUTTON_Y},
};

// The Pro Controller shares the table of the Classic Controller.
static_assert((int)WPAD_PRO_BUTTON_UP == (int)WPAD_CLASSIC_BUTTON_UP);
static_assert((int)WPAD_PRO_BUTTON_DOWN == (int)WPAD_CLASSIC_BUTTON_DOWN);
static_assert((int)WPAD_PRO_BUTTON_LEFT == (int)WPAD_CLASSIC_BUTTON_LEFT);
static_assert((int)WPAD_PRO_BUTTON_RIGHT == (int)WPAD_CLASSIC_BUTTON_RIGHT);
static_assert((int)WPAD_PRO_BUTTON_L == (int)WPAD_CLASSIC_BUTTON_L);
static_assert((int)WPAD_PRO_BUTTON_R == (int)WPAD_CLASSIC_BUTTON_R);
static_assert((int)WPAD_PRO_BUTTON_ZL == (int)WPAD_CLASSIC_BUTTON_ZL);
static_assert((int)WPAD_PRO_BUTTON_ZR == (int)WPAD_CLASSIC_BUTTON_ZR);
static_assert((int)WPAD_PRO_BUTTON_A == (int)WPAD_CLASSIC_BUTTON_A);
static_assert((int)WPAD_PRO_BUTTON_B == (int)WPAD_CLASSIC_BUTTON_B);
static_assert((int)WPAD_PRO_BUTTON_X == (int)WPAD_CLASSIC_BUTTON_X);
static_assert((int)WPAD_PRO_BUTTON_Y == (int)WPAD_CLASSIC_BUTTON_Y);
static_assert((int)WPAD_PRO_BUTTON_PLUS == (int)WPAD_CLASSIC_BUTTON_PLUS);
static_assert((int)WPAD_PRO_BUTTON_MINUS == (int)WPAD_CLASSIC_BUTTON_MINUS);

// How far the stick has to be from the center, from 0 to 1. A direction that is already held needs
// less, so that a stick that trembles does not press it again and again.
constexpr float kStickPressDistance = 0.5f;
constexpr float kStickReleaseDistance = 0.35f;

ActionSet findStickMovements(const KPADVec2D &stick, const ActionSet &previouslyHeld)
{
   const auto isPushed = [&](Action direction, float distance) {
      const bool wasPushed = previouslyHeld.test(static_cast<size_t>(direction));
      return distance > (wasPushed ? kStickReleaseDistance : kStickPressDistance);
   };
   ActionSet movements;
   movements.set(static_cast<size_t>(Action::MoveUp), isPushed(Action::MoveUp, stick.y));
   movements.set(static_cast<size_t>(Action::MoveDown), isPushed(Action::MoveDown, -stick.y));
   movements.set(static_cast<size_t>(Action::MoveLeft), isPushed(Action::MoveLeft, -stick.x));
   movements.set(static_cast<size_t>(Action::MoveRight), isPushed(Action::MoveRight, stick.x));
   return movements;
}

bool hasNunchuk(const KPADStatus &status)
{
   return status.extensionType == WPAD_EXT_NUNCHUK ||
          status.extensionType == WPAD_EXT_MPLUS_NUNCHUK;
}

ActionSet findExtensionActions(const KPADStatus &status, const ActionSet &previouslyHeld)
{
   switch (status.extensionType) {
   case WPAD_EXT_NUNCHUK:
   case WPAD_EXT_MPLUS_NUNCHUK:
      // C and Z can arrive with the buttons of the Wiimote.
      return findActions(kNunchukButtons, status.nunchuk.hold | status.hold) |
             findStickMovements(status.nunchuk.stick, previouslyHeld);
   case WPAD_EXT_CLASSIC:
   case WPAD_EXT_MPLUS_CLASSIC:
      return findActions(kClassicButtons, status.classic.hold) |
             findStickMovements(status.classic.leftStick, previouslyHeld);
   case WPAD_EXT_PRO_CONTROLLER:
      return findActions(kClassicButtons, status.pro.hold) |
             findStickMovements(status.pro.leftStick, previouslyHeld);
   default:
      return {};
   }
}

} // namespace

WirelessControllers::WirelessControllers()
{
   KPADInit();
   // Without it, the Pro Controller is never found.
   WPADEnableURCC(TRUE);
}

WirelessControllers::~WirelessControllers()
{
   KPADShutdown();
}

void WirelessControllers::update()
{
   for (int channel = 0; channel < kChannelCount; ++channel) {
      Controller &controller = controllers[channel];
      KPADStatus status = {};
      KPADError readError = KPAD_ERROR_OK;
      const uint32_t sampleCount =
         KPADReadEx(static_cast<KPADChan>(channel), &status, 1, &readError);
      if (readError == KPAD_ERROR_OK && sampleCount > 0) {
         readController(status, controller);
      } else if (readError == KPAD_ERROR_OK || readError == KPAD_ERROR_NO_SAMPLES) {
         controller.wiimote.pressed.reset();
         controller.extension.pressed.reset();
      } else {
         controller = {};
      }
   }
}

void WirelessControllers::readController(const KPADStatus &status, Controller &controller)
{
   const bool isWiimote = status.extensionType != WPAD_EXT_PRO_CONTROLLER;
   const uint32_t wiimoteButtons = isWiimote ? status.hold : 0;

   // It is decided when the D-pad goes down: releasing B first must not move the selection.
   if (!(controller.wiimoteButtons & kVerticalButtons)) {
      controller.isPaging = (wiimoteButtons & WPAD_BUTTON_B) != 0;
   }
   controller.wiimoteButtons = wiimoteButtons;
   const ActionSet verticalActions = controller.isPaging
                                        ? findActions(kWiimotePages, wiimoteButtons)
                                        : findActions(kWiimoteMovements, wiimoteButtons);
   controller.wiimote.update(findActions(kWiimoteButtons, wiimoteButtons) | verticalActions);
   controller.extension.update(findExtensionActions(status, controller.extension.held));
   controller.extensionLayout =
      hasNunchuk(status) ? ButtonLayout::Wiimote : ButtonLayout::Gamepad;

   // The button that turns a controller on must not do anything else.
   if (!controller.isConnected) {
      controller.wiimote.pressed.reset();
      controller.extension.pressed.reset();
   }
   controller.isConnected = true;
}

void WirelessControllers::Buttons::update(const ActionSet &nowHeld)
{
   pressed = nowHeld & ~held;
   held = nowHeld;
}

ActionSet WirelessControllers::pressedActions() const
{
   ActionSet actions;
   for (const Controller &controller : controllers) {
      actions |= controller.wiimote.pressed | controller.extension.pressed;
   }
   return actions;
}

ActionSet WirelessControllers::heldActions() const
{
   ActionSet actions;
   for (const Controller &controller : controllers) {
      actions |= controller.wiimote.held | controller.extension.held;
   }
   return actions;
}

std::optional<ButtonLayout> WirelessControllers::pressedLayout() const
{
   std::optional<ButtonLayout> layout;
   for (const Controller &controller : controllers) {
      if (controller.wiimote.pressed.any()) layout = ButtonLayout::Wiimote;
      if (controller.extension.pressed.any()) layout = controller.extensionLayout;
   }
   return layout;
}

} // namespace input
