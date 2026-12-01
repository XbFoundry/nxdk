#include <zlib.h>

int main(void)
{
    const unsigned char input[] = {1, 2, 3};
    return crc32(0, input, sizeof(input)) == 0x55bc801dUL ? 0 : 1;
}
