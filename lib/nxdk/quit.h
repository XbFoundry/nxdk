// SPDX-License-Identifier: MIT

#ifndef NXDK_QUIT_H
#define NXDK_QUIT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    NX_QUIT_BUTTON_START = 1u << 0,
    NX_QUIT_BUTTON_BACK = 1u << 1,
    NX_QUIT_BUTTON_LEFT_TRIGGER = 1u << 2,
    NX_QUIT_BUTTON_RIGHT_TRIGGER = 1u << 3,
    NX_QUIT_BUTTON_WHITE = 1u << 4,
    NX_QUIT_BUTTON_BLACK = 1u << 5,
    NX_QUIT_BUTTON_A = 1u << 6,
    NX_QUIT_BUTTON_B = 1u << 7,
    NX_QUIT_BUTTON_X = 1u << 8,
    NX_QUIT_BUTTON_Y = 1u << 9,
    NX_QUIT_BUTTON_DPAD_UP = 1u << 10,
    NX_QUIT_BUTTON_DPAD_DOWN = 1u << 11,
    NX_QUIT_BUTTON_DPAD_LEFT = 1u << 12,
    NX_QUIT_BUTTON_DPAD_RIGHT = 1u << 13,
    NX_QUIT_BUTTON_LEFT_STICK = 1u << 14,
    NX_QUIT_BUTTON_RIGHT_STICK = 1u << 15,
    NX_QUIT_DEFAULT_CHORD = NX_QUIT_BUTTON_START | NX_QUIT_BUTTON_BACK |
        NX_QUIT_BUTTON_LEFT_TRIGGER | NX_QUIT_BUTTON_RIGHT_TRIGGER |
        NX_QUIT_BUTTON_WHITE | NX_QUIT_BUTTON_BLACK
};

typedef enum {
    NX_QUIT_REBOOT = 0,
    NX_QUIT_LAUNCH_XBE,
    NX_QUIT_RESTART_XBE
} NxQuitAction;

/**
 * Checks whether all buttons in a chord are pressed on a single controller.
 * Pass zero for the default Start + Back + LT + RT + White + Black chord.
 * Extra pressed buttons do not affect the result.
 */
bool nxQuitChordPressed(uint32_t pressed, uint32_t chord);

/**
 * Reboots the console, launches another XBE, or restarts the current XBE.
 * The default action (zero) is NX_QUIT_REBOOT.
 * Only NX_QUIT_LAUNCH_XBE uses xbePath, which must be a nonempty XBE path.
 * Save state and release application resources before calling. The function
 * returns if the action could not be started.
 */
void nxQuit(NxQuitAction action, const char *xbePath);

#ifdef __cplusplus
}
#endif

#endif
