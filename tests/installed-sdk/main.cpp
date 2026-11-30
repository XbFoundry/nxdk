#include <vector>
#include <zlib.h>

int main()
{
    const std::vector<unsigned char> input = {1, 2, 3};
    return compressBound(input.size()) > input.size() ? 0 : 1;
}
