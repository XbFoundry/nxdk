#include <jitterentropy.h>
#include <nxdk/jitterentropy.h>

#ifndef JENT_STATIC_LIB
#error The JitterEntropy target must select static linkage.
#endif

int main(void)
{
    unsigned char byte;
    return nxJitterEntropy(&byte, sizeof(byte));
}
