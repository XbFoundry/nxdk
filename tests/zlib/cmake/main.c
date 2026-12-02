#include <zlib.h>

#ifndef Z_SOLO
#error The ZLIB target must select the freestanding zlib API.
#endif

int main(void)
{
    return zlibVersion()[0] == '\0';
}
