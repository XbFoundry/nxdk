// SPDX-License-Identifier: MIT

#ifndef NXDK_QUIT_SDL_H
#define NXDK_QUIT_SDL_H

#include "quit.h"
#include <SDL3/SDL_gamepad.h>

/**
 * Checks the quit chord on an open SDL3 gamepad after updating its input state.
 * Uses the Xbox SDL mapping for White/Black and treats triggers as pressed
 * after half travel. Pass zero for the default chord.
 */
static inline bool nxSdlQuitChordPressed(SDL_Gamepad *gamepad, uint32_t chord)
{
    static const struct {
        SDL_GamepadButton button;
        uint32_t mask;
    } buttons[] = {
        {SDL_GAMEPAD_BUTTON_START, NX_QUIT_BUTTON_START},
        {SDL_GAMEPAD_BUTTON_BACK, NX_QUIT_BUTTON_BACK},
        {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, NX_QUIT_BUTTON_WHITE},
        {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, NX_QUIT_BUTTON_BLACK},
        {SDL_GAMEPAD_BUTTON_SOUTH, NX_QUIT_BUTTON_A},
        {SDL_GAMEPAD_BUTTON_EAST, NX_QUIT_BUTTON_B},
        {SDL_GAMEPAD_BUTTON_WEST, NX_QUIT_BUTTON_X},
        {SDL_GAMEPAD_BUTTON_NORTH, NX_QUIT_BUTTON_Y},
        {SDL_GAMEPAD_BUTTON_DPAD_UP, NX_QUIT_BUTTON_DPAD_UP},
        {SDL_GAMEPAD_BUTTON_DPAD_DOWN, NX_QUIT_BUTTON_DPAD_DOWN},
        {SDL_GAMEPAD_BUTTON_DPAD_LEFT, NX_QUIT_BUTTON_DPAD_LEFT},
        {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, NX_QUIT_BUTTON_DPAD_RIGHT},
        {SDL_GAMEPAD_BUTTON_LEFT_STICK, NX_QUIT_BUTTON_LEFT_STICK},
        {SDL_GAMEPAD_BUTTON_RIGHT_STICK, NX_QUIT_BUTTON_RIGHT_STICK},
    };

    uint32_t pressed = 0;
    for (size_t index = 0; index < SDL_arraysize(buttons); ++index) {
        if (SDL_GetGamepadButton(gamepad, buttons[index].button)) {
            pressed |= buttons[index].mask;
        }
    }
    if (SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > SDL_JOYSTICK_AXIS_MAX / 2) {
        pressed |= NX_QUIT_BUTTON_LEFT_TRIGGER;
    }
    if (SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > SDL_JOYSTICK_AXIS_MAX / 2) {
        pressed |= NX_QUIT_BUTTON_RIGHT_TRIGGER;
    }
    return nxQuitChordPressed(pressed, chord);
}

#endif
