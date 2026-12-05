// SPDX-License-Identifier: MIT

#include <stdbool.h>

#include <hal/debug.h>
#include <hal/video.h>
#include <hal/xbox.h>

#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

static const struct {
    const char *name;
    const char *path;
} samples[] = {
#include "sample-list.inc"
};

enum {
    SAMPLE_COUNT = SDL_arraysize(samples),
    SAMPLES_PER_PAGE = 17
};

static void draw_menu(int selected, const char *error)
{
    debugClearScreen();
    debugMoveCursor(40, 42);
    debugPrint("XBDK Samples");
    debugMoveCursor(40, 65);
    debugPrint("D-pad: Choose a sample    A: Launch");
    debugMoveCursor(40, 82);
    debugPrint("Start + Back + LT + RT + White + Black: Return from a sample");

    int first = selected / SAMPLES_PER_PAGE * SAMPLES_PER_PAGE;
    for (int row = 0; row < SAMPLES_PER_PAGE && first + row < SAMPLE_COUNT; ++row) {
        int index = first + row;
        debugMoveCursor(40, 100 + row * 17);
        debugPrint("%c %s", index == selected ? '>' : ' ', samples[index].name);
    }

    if (error) {
        debugMoveCursor(40, 410);
        debugPrint("%s", error);
    }
}

int main(void)
{
    XVideoSetMode(640, 480, 32, REFRESH_DEFAULT);

    SDL_SetMainReady();
    if (!SDL_Init(SDL_INIT_GAMEPAD)) {
        draw_menu(0, "Could not initialize controller input.");
        while (true) {
            SDL_Delay(1000);
        }
    }

    int selected = 0;
    draw_menu(selected, NULL);
    while (true) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
            case SDL_EVENT_GAMEPAD_ADDED:
                SDL_OpenGamepad(event.gdevice.which);
                break;
            case SDL_EVENT_GAMEPAD_REMOVED: {
                SDL_Gamepad *gamepad = SDL_GetGamepadFromID(event.gdevice.which);
                if (gamepad) {
                    SDL_CloseGamepad(gamepad);
                }
                break;
            }
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                switch (event.gbutton.button) {
                case SDL_GAMEPAD_BUTTON_DPAD_UP:
                    selected = (selected + SAMPLE_COUNT - 1) % SAMPLE_COUNT;
                    draw_menu(selected, NULL);
                    break;
                case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
                    selected = (selected + 1) % SAMPLE_COUNT;
                    draw_menu(selected, NULL);
                    break;
                case SDL_GAMEPAD_BUTTON_SOUTH:
                    XLaunchXBE(samples[selected].path);
                    draw_menu(selected, "Sample could not be launched.");
                    break;
                }
                break;
            }
        }
        SDL_Delay(16);
    }
}
