#include <SDL3_image/SDL_image.h>

int main(void)
{
    SDL_Surface *image = IMG_Load("D:\\image.png");
    SDL_DestroySurface(image);
    return 0;
}
