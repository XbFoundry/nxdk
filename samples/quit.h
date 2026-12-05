// SPDX-License-Identifier: MIT

#ifndef XBDK_SAMPLES_QUIT_H
#define XBDK_SAMPLES_QUIT_H

#include <stdbool.h>

#ifdef XBDK_SAMPLE_BUNDLE
#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <hal/debug.h>
#include <handleapi.h>
#include <nxdk/path.h>
#include <nxdk/quit_sdl.h>
#include <processthreadsapi.h>
#include <string.h>
#include <windef.h>

static inline void sampleReturnToLauncher(void)
{
    char path[MAX_PATH];
    nxGetCurrentXbeNtPath(path);
    // A bundled demo is at <bundle root>\samples\<demo>\default.xbe.
    char *rootEnd = path;
    for (int component = 0; component < 3; ++component) {
        rootEnd = strrchr(path, '\\');
        if (!rootEnd) {
            return;
        }
        *rootEnd = '\0';
    }

    const char launcher[] = "\\default.xbe";
    size_t rootLength = (size_t)(rootEnd - path);
    if (rootLength + sizeof(launcher) <= sizeof(path)) {
        memcpy(path + rootLength, launcher, sizeof(launcher));
        nxQuit(NX_QUIT_LAUNCH_XBE, path);
    }
}

static inline bool sampleQuitRequested(void)
{
    static bool attempted = false;
    static bool initialized = false;
    static SDL_Gamepad *pads[4];
    static size_t openCount;
    static Uint64 nextPoll;

    if (!attempted) {
        attempted = true;
        SDL_SetMainReady();
        bool ownsEvents = !SDL_WasInit(SDL_INIT_GAMEPAD | SDL_INIT_VIDEO);
        initialized = SDL_WasInit(SDL_INIT_GAMEPAD) || SDL_InitSubSystem(SDL_INIT_GAMEPAD);
        if (initialized && ownsEvents) {
            SDL_SetGamepadEventsEnabled(false);
            SDL_SetJoystickEventsEnabled(false);
        }
    }
    Uint64 now = SDL_GetTicks();
    if (!initialized || now < nextPoll) {
        return false;
    }
    nextPoll = now + 16;

    SDL_UpdateGamepads();
    for (size_t index = 0; index < openCount;) {
        if (SDL_GamepadConnected(pads[index])) {
            ++index;
        } else {
            SDL_CloseGamepad(pads[index]);
            pads[index] = pads[--openCount];
        }
    }

    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    for (int index = 0; index < count && openCount < SDL_arraysize(pads); ++index) {
        size_t slot = 0;
        while (slot < openCount && SDL_GetGamepadID(pads[slot]) != ids[index]) {
            ++slot;
        }
        if (slot == openCount) {
            SDL_Gamepad *pad = SDL_OpenGamepad(ids[index]);
            if (pad) {
                pads[openCount++] = pad;
            }
        }
    }
    SDL_free(ids);

    for (size_t index = 0; index < openCount; ++index) {
        if (nxSdlQuitChordPressed(pads[index], 0)) {
            return true;
        }
    }
    return false;
}

static inline void sampleQuitPoll(void)
{
    if (sampleQuitRequested()) {
        sampleReturnToLauncher();
    }
}

static inline void sampleQuitDelay(unsigned int milliseconds)
{
    while (milliseconds > 0) {
        sampleQuitPoll();
        unsigned int interval = milliseconds < 16 ? milliseconds : 16;
        SDL_Delay(interval);
        milliseconds -= interval;
    }
}

// Keep polling the controller while a demo is blocked in network setup or I/O.
static inline int sampleRunWithQuit(LPTHREAD_START_ROUTINE run)
{
    HANDLE worker = CreateThread(NULL, 0, run, NULL, 0, NULL);
    if (worker) {
        CloseHandle(worker);
    } else {
        debugPrint("Could not start the sample thread.\n");
    }
    while (true) {
        sampleQuitDelay(16);
    }
}
#else
static inline void sampleReturnToLauncher(void) {}
static inline bool sampleQuitRequested(void) { return false; }
static inline void sampleQuitPoll(void) {}
#define sampleQuitDelay Sleep
#define sampleRunWithQuit(run) ((int)(run)(NULL))
#endif

#endif
