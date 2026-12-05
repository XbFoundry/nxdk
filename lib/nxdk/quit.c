// SPDX-License-Identifier: MIT

#include "quit.h"
#include "path.h"
#include <hal/xbox.h>
#include <windef.h>

bool nxQuitChordPressed(uint32_t pressed, uint32_t chord)
{
    if (chord == 0) {
        chord = NX_QUIT_DEFAULT_CHORD;
    }
    return (pressed & chord) == chord;
}

void nxQuit(NxQuitAction action, const char *xbePath)
{
    switch (action) {
    case NX_QUIT_REBOOT:
        XReboot();
        break;
    case NX_QUIT_LAUNCH_XBE:
        if (xbePath && *xbePath) {
            XLaunchXBE(xbePath);
        }
        break;
    case NX_QUIT_RESTART_XBE: {
        char currentPath[MAX_PATH];
        nxGetCurrentXbeNtPath(currentPath);
        XLaunchXBE(currentPath);
        break;
    }
    }
}
