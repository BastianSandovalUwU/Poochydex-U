#include "gamepad.h"

#include <algorithm>
#include <iterator>

#include <SDL.h>
#include <vpad/input.h>

#include "gfx/renderer.h"

namespace input {

namespace {

constexpr uint64_t kRepeatDelayMilliseconds = 350;
constexpr uint64_t kRepeatIntervalMilliseconds = 90;

constexpr ActionButtons kActionButtons[] = {
   {Action::MoveUp, VPAD_BUTTON_UP | VPAD_STICK_L_EMULATION_UP},
   {Action::MoveDown, VPAD_BUTTON_DOWN | VPAD_STICK_L_EMULATION_DOWN},
   {Action::MoveLeft, VPAD_BUTTON_LEFT | VPAD_STICK_L_EMULATION_LEFT},
   {Action::MoveRight, VPAD_BUTTON_RIGHT | VPAD_STICK_L_EMULATION_RIGHT},
   {Action::PreviousPage, VPAD_BUTTON_L},
   {Action::NextPage, VPAD_BUTTON_R},
   {Action::PreviousPokemon, VPAD_BUTTON_ZL},
   {Action::NextPokemon, VPAD_BUTTON_ZR},
   {Action::Open, VPAD_BUTTON_A},
   {Action::Back, VPAD_BUTTON_B},
   {Action::NextPicture, VPAD_BUTTON_X},
   {Action::ToggleLanguage, VPAD_BUTTON_PLUS},
   {Action::ToggleTv, VPAD_BUTTON_MINUS},
   {Action::ToggleForms, VPAD_BUTTON_Y},
   {Action::ToggleMusic, VPAD_BUTTON_Y},
   {Action::PlayCry, VPAD_BUTTON_L},
   {Action::ChooseGame, VPAD_BUTTON_DOWN},
   {Action::Retry, VPAD_BUTTON_Y},
   {Action::OpenFilters, VPAD_BUTTON_X},
   {Action::MarkFilter, VPAD_BUTTON_A},
   {Action::ClearFilters, VPAD_BUTTON_Y},
};

// Empty when nothing touches the screen.
std::optional<SDL_FPoint> readTouchedPoint(const VPADStatus &status,
                                           const std::optional<SDL_FPoint> &previousPoint)
{
   if (!status.tpNormal.touched) return std::nullopt;
   // The position is not accurate when the finger is arriving or leaving.
   if (status.tpNormal.validity != VPAD_VALID) return previousPoint;

   static_assert(gfx::kScreenWidth == 1280 && gfx::kScreenHeight == 720);
   VPADTouchData touch;
   VPADGetTPCalibratedPointEx(VPAD_CHAN_0, VPAD_TP_1280X720, &touch, &status.tpNormal);
   return SDL_FPoint{(float)std::clamp<int>((int16_t)touch.x, 0, gfx::kScreenWidth - 1),
                     (float)std::clamp<int>((int16_t)touch.y, 0, gfx::kScreenHeight - 1)};
}

} // namespace

void Gamepad::update(float elapsedSeconds)
{
   VPADStatus status;
   VPADReadError readError;
   VPADRead(VPAD_CHAN_0, &status, 1, &readError);

   uint32_t pressedButtons = 0;
   if (readError == VPAD_READ_SUCCESS) {
      heldButtons = status.hold;
      pressedButtons = status.trigger;
      touchedPoint = readTouchedPoint(status, touchedPoint);
   } else if (readError != VPAD_READ_NO_SAMPLES) {
      heldButtons = 0;
      touchedPoint.reset();
   }
   touches.update(touchedPoint, elapsedSeconds);

   wirelessControllers.update();
   if (pressedButtons != 0 || touchedPoint) lastLayout = ButtonLayout::Gamepad;
   lastLayout = wirelessControllers.pressedLayout().value_or(lastLayout);
   updateStates(
      findActions(kActionButtons, pressedButtons) | wirelessControllers.pressedActions(),
      findActions(kActionButtons, heldButtons) | wirelessControllers.heldActions());
}

void Gamepad::updateStates(const ActionSet &pressedActions, const ActionSet &heldActions)
{
   const uint64_t currentMilliseconds = SDL_GetTicks64();
   for (size_t actionIndex = 0; actionIndex < std::size(states); ++actionIndex) {
      ActionState &state = states[actionIndex];
      state.isPressed = pressedActions.test(actionIndex);
      state.isHeld = heldActions.test(actionIndex);
      state.isRepeated = !state.isPressed && state.isHeld &&
                         currentMilliseconds >= state.nextRepeatMilliseconds;
      if (state.isPressed) {
         state.nextRepeatMilliseconds = currentMilliseconds + kRepeatDelayMilliseconds;
      } else if (state.isRepeated) {
         state.nextRepeatMilliseconds = currentMilliseconds + kRepeatIntervalMilliseconds;
      }
   }
}

bool Gamepad::isPressed(Action action) const
{
   return stateOf(action).isPressed;
}

bool Gamepad::isPressedOrRepeated(Action action) const
{
   const ActionState &state = stateOf(action);
   return state.isPressed || state.isRepeated;
}

bool Gamepad::isHeld(Action action) const
{
   return stateOf(action).isHeld;
}

void Gamepad::press(Action action)
{
   stateOf(action).isPressed = true;
}

ButtonLayout Gamepad::buttonLayout() const
{
   return lastLayout;
}

const TouchScreen &Gamepad::touchScreen() const
{
   return touches;
}

void Gamepad::discardTouch()
{
   touches.discard();
}

Gamepad::ActionState &Gamepad::stateOf(Action action)
{
   return states[static_cast<int>(action)];
}

const Gamepad::ActionState &Gamepad::stateOf(Action action) const
{
   return states[static_cast<int>(action)];
}

} // namespace input
