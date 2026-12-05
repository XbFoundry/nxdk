#include <hal/debug.h>
#include <hal/video.h>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <windows.h>
#include <pbkit/pbkit.h>
#include <stdbool.h>
#include "../quit.h"

int main(void)
{
    SDL_Gamepad *pad = NULL;
    static SDL_Event e;
    bool pbk_init = false, sdl_init = false;

    XVideoSetMode(640, 480, 32, REFRESH_DEFAULT);

    SDL_SetMainReady();
    sdl_init = SDL_Init(SDL_INIT_GAMEPAD);
    if (!sdl_init) {
        debugPrint("SDL_Init failed: %s\n", SDL_GetError());
        goto wait_then_cleanup;
    }

    pbk_init = pb_init() == 0;
    if (!pbk_init) {
        debugPrint("pbkit init failed\n");
        goto wait_then_cleanup;
    }

    pb_show_front_screen();

    while (1) {
        pb_wait_for_vbl();
        pb_target_back_buffer();
        pb_reset();
        pb_fill(0, 0, 640, 480, 0);
        pb_erase_text_screen();

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_GAMEPAD_ADDED) {
                SDL_Gamepad *new_pad = SDL_OpenGamepad(e.gdevice.which);
                if (pad == NULL) {
                    pad = new_pad;
                }
            } else if (e.type == SDL_EVENT_GAMEPAD_REMOVED) {
                if (pad == SDL_GetGamepadFromID(e.gdevice.which)) {
                    pad = NULL;
                }
                SDL_CloseGamepad(SDL_GetGamepadFromID(e.gdevice.which));
            } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                if (e.gbutton.button == SDL_GAMEPAD_BUTTON_START) {
                    pad = (SDL_GetGamepadFromID(e.gdevice.which));
                }
            }
        }

        if (sampleQuitRequested()) {
            break;
        }
        SDL_UpdateGamepads();
        if (pad == NULL) {
            pb_print("Press start on a controller to test\n");
        } else {
            pb_print(
                "Testing Controller %d.\n"
                "Press Start on another controller to test\n\n"
                "Axis:\n"
                "- Lstick: x=%d, y=%d\n"
                "- Rstick: x=%d, y=%d\n"
                "- Ltrig: %d\n"
                "- Rtrig: %d\n"
                "Buttons:\n"
                "- A:%d B:%d X:%d Y:%d\n"
                "- Back:%d Start:%d White:%d Black:%d\n"
                "- Up:%d Down:%d Left:%d Right:%d\n"
                "- Lstick:%d, Rstick:%d\n"
                "- Vendor: %04x Product: %04x\n",
                SDL_GetGamepadPlayerIndex(pad),
                SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX),
                SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY),
                SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX),
                SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY),
                SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER),
                SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_WEST),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_NORTH),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_STICK),
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK),
                SDL_GetGamepadVendor(pad), SDL_GetGamepadProduct(pad));

            SDL_RumbleGamepad(pad, SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) * 2,
                              SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) * 2,
                              100);
        }
        pb_draw_text_screen();
        while (pb_busy())
            ;
        while (pb_finished())
            ;
    }
    goto cleanup;

wait_then_cleanup:
    Sleep(5000);

cleanup:
    if (pbk_init) {
        pb_kill();
    }
    if (pad != NULL) {
        SDL_CloseGamepad(pad);
    }
    if (sdl_init) {
        SDL_Quit();
    }

    sampleReturnToLauncher();
    return 0;
}
