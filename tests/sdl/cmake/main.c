#include <SDL3/SDL.h>

int main(void)
{
    if (!SDL_Init(0)) {
        return 1;
    }
    SDL_Quit();
    return 0;
}
