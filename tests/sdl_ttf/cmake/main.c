#include <SDL3_ttf/SDL_ttf.h>

int main(void)
{
    if (!TTF_Init()) {
        return 1;
    }
    TTF_Quit();
    return 0;
}
