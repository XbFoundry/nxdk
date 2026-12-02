#include <bcrypt.h>
#include <stddef.h>

int main(void)
{
    UCHAR byte;
    return BCRYPT_SUCCESS(BCryptGenRandom(NULL, &byte, 0, BCRYPT_USE_SYSTEM_PREFERRED_RNG)) ? 0 : 1;
}
