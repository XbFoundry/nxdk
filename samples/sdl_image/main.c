#include <hal/debug.h>
#include <hal/video.h>
#include <nxdk/mount.h>

#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include "../quit.h"

static const int SCREEN_WIDTH = 640;
static const int SCREEN_HEIGHT = 480;

int main(void)
{
    XVideoSetMode(SCREEN_WIDTH, SCREEN_HEIGHT, 32, REFRESH_DEFAULT);

    // The disc's D: drive can point to the bundle root above this sample.
    if (!nxMountCurrentXbeDirectory('S')) {
        debugPrint("Could not mount the sample directory.\n");
        SDL_Delay(5000);
        return 1;
    }

    SDL_SetMainReady();
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        debugPrint("SDL_Init failed: %s\n", SDL_GetError());
        SDL_Delay(5000);
        nxUnmountDrive('S');
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("SDL3_image sample", SCREEN_WIDTH, SCREEN_HEIGHT, 0);
    SDL_Surface *image = NULL;
    int result = 1;
    if (!window) {
        goto cleanup;
    }

    SDL_Surface *screen = SDL_GetWindowSurface(window);
    image = IMG_Load("S:\\testimg.jpg");
    if (!screen || !image) {
        goto cleanup;
    }

    if (!SDL_BlitSurface(image, NULL, screen, NULL) || !SDL_UpdateWindowSurface(window)) {
        goto cleanup;
    }

    bool running = true;
    while (running && !sampleQuitRequested()) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }
        SDL_Delay(16);
    }
    result = 0;

cleanup:
    if (result != 0) {
        debugPrint("SDL3_image sample failed: %s\n", SDL_GetError());
        SDL_Delay(5000);
    }
    SDL_DestroySurface(image);
    if (window) {
        SDL_DestroyWindow(window);
    }
    SDL_Quit();
    nxUnmountDrive('S');
    sampleReturnToLauncher();
    return result;
}
