#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>

int main(void)
{
    if (!SDL_Init(0) || !TTF_Init()) {
        return 1;
    }
    SDL_DestroySurface(IMG_Load("D:\\image.png"));
    TTF_Quit();
    SDL_Quit();
    return 0;
}
