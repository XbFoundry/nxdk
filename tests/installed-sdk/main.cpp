#include <vector>
#include <zlib.h>

int main()
{
    const std::vector<unsigned char> input = {1, 2, 3};
    return crc32(0, input.data(), input.size()) == 0x55bc801dUL ? 0 : 1;
}
