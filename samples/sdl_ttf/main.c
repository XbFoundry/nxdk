#include <hal/debug.h>
#include <hal/video.h>
#include <nxdk/mount.h>
#include <nxdk/path.h>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <windows.h>
#include <stdbool.h>
#include <string.h>

static const int SCREEN_WIDTH = 640;
static const int SCREEN_HEIGHT = 480;

int main(void)
{
    bool initialized_SDL = false;
    bool initialized_TTF = false;
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *texture = NULL;

    XVideoSetMode(640, 480, 32, REFRESH_DEFAULT);

    // The disc's D: drive can point to the bundle root above this sample.
    char asset_directory[MAX_PATH];
    nxGetCurrentXbeNtPath(asset_directory);
    char *xbe_name = strrchr(asset_directory, '\\');
    if (xbe_name) {
        xbe_name[1] = '\0';
    }
    if (!xbe_name || !nxMountDrive('S', asset_directory)) {
        debugPrint("Could not mount the sample directory.\n");
        Sleep(2000);
        return 1;
    }

    SDL_SetMainReady();
    initialized_SDL = SDL_Init(SDL_INIT_VIDEO);
    if (!initialized_SDL) {
        debugPrint("SDL_Init failed: %s", SDL_GetError());
        Sleep(2000);
        goto cleanup;
    }

    initialized_TTF = TTF_Init();
    if (!initialized_TTF) {
        debugPrint("TTF_Init failed: %s", SDL_GetError());
        Sleep(2000);
        goto cleanup;
    }

    SDL_Surface *surface;
    TTF_Font *font;

    window = SDL_CreateWindow("xbdk SDL3_ttf sample", SCREEN_WIDTH, SCREEN_HEIGHT, 0);
    if (window == NULL) {
        debugPrint("Window creation failed: %s", SDL_GetError());
        Sleep(2000);
        goto cleanup;
    }

    renderer = SDL_CreateRenderer(window, NULL);
    if (renderer == NULL) {
        debugPrint("CreateRenderer failed: %s\n", SDL_GetError());
        Sleep(2000);
        goto cleanup;
    }

    const char *font_path = "S:\\vegur-regular.ttf";
    const int font_size = 96;
    font = TTF_OpenFont(font_path, font_size);
    if (font == NULL) {
        debugPrint("Couldn't load font: %s", SDL_GetError());
        Sleep(2000);
        goto cleanup;
    }

    SDL_Color font_color = {0x7F, 0xFF, 0x7F, 0xFF};
    surface = TTF_RenderText_Blended(font, "xbdk", 0, font_color);
    TTF_CloseFont(font);
    if (surface == NULL) {
        debugPrint("TTF_RenderText failed: %s", SDL_GetError());
        Sleep(2000);
        goto cleanup;
    }

    texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (texture == NULL) {
        debugPrint("Couldn't create texture: %s\n", SDL_GetError());
        Sleep(2000);
        goto cleanup;
    }

    SDL_FRect outputPosition;
    int window_height, window_width;
    SDL_GetWindowSize(window, &window_width, &window_height);
    SDL_GetTextureSize(texture, &outputPosition.w, &outputPosition.h);
    outputPosition.x = window_width / 2 - outputPosition.w / 2;
    outputPosition.y = window_height / 2 - outputPosition.h / 2;

    /* Main render loop */
    bool running = true;
    while (running) {
        /* Check for events */
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
            case SDL_EVENT_QUIT:
                running = false;
                break;
            default:
                break;
            }
        }

        SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0xFF);
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, NULL, &outputPosition);
        SDL_RenderPresent(renderer);
    }

cleanup:
    if (texture != NULL) {
        SDL_DestroyTexture(texture);
    }
    if (renderer != NULL) {
        SDL_DestroyRenderer(renderer);
    }
    if (window != NULL) {
        SDL_DestroyWindow(window);
    }
    if (initialized_TTF) {
        TTF_Quit();
    }
    if (initialized_SDL) {
        SDL_Quit();
    }
    nxUnmountDrive('S');

    return 0;
}
