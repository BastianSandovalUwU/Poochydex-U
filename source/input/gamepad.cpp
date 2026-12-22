#include "gamepad.h"

#include <SDL.h>
#include <vpad/input.h>

namespace input {

namespace {

constexpr uint64_t kRepeatDelayMilliseconds = 350;
constexpr uint64_t kRepeatIntervalMilliseconds = 90;

struct ActionButtons {
   Action action;
   uint32_t buttons;
};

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
   {Action::ToggleShiny, VPAD_BUTTON_X},
   {Action::ToggleLanguage, VPAD_BUTTON_PLUS},
   {Action::Retry, VPAD_BUTTON_Y},
   {Action::OpenFilters, VPAD_BUTTON_X},
   {Action::MarkFilter, VPAD_BUTTON_A},
   {Action::ClearFilters, VPAD_BUTTON_Y},
};

} // namespace

void Gamepad::update()
{
   VPADStatus status;
   VPADReadError readError;
   VPADRead(VPAD_CHAN_0, &status, 1, &readError);

   uint32_t pressedButtons = 0;
   if (readError == VPAD_READ_SUCCESS) {
      heldButtons = status.hold;
      pressedButtons = status.trigger;
   } else if (readError != VPAD_READ_NO_SAMPLES) {
      heldButtons = 0;
   }

   const uint64_t currentMilliseconds = SDL_GetTicks64();
   for (const ActionButtons &entry : kActionButtons) {
      ActionState &state = stateOf(entry.action);
      state.isPressed = (pressedButtons & entry.buttons) != 0;
      state.isRepeated = !state.isPressed && (heldButtons & entry.buttons) != 0 &&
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

Gamepad::ActionState &Gamepad::stateOf(Action action)
{
   return states[static_cast<int>(action)];
}

const Gamepad::ActionState &Gamepad::stateOf(Action action) const
{
   return states[static_cast<int>(action)];
}

} // namespace input
