// SPDX-License-Identifier: MIT

#include <math.h>

long double exp2l(long double x)
{
    if (!__builtin_isfinite(x)) {
        return x < 0.0L ? 0.0L : x;
    }

    // F2XM1 requires a fraction in [-1, 1]. FSCALE applies the integer part.
    __asm__("fld %%st(0)\n\t"
            "frndint\n\t"
            "fxch %%st(1)\n\t"
            "fsub %%st(1), %%st(0)\n\t"
            "f2xm1\n\t"
            "fld1\n\t"
            "faddp\n\t"
            "fscale\n\t"
            "fstp %%st(1)"
            : "+t"(x)
            :
            : "st(1)", "st(2)");
    return x;
}

double exp2(double x)
{
    return (double)exp2l(x);
}

float exp2f(float x)
{
    return (float)exp2l(x);
}

long lrintl(long double x)
{
    long result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(x) : "st");
    return result;
}

long lrint(double x)
{
    return lrintl(x);
}

long lrintf(float x)
{
    return lrintl(x);
}

long long llrintl(long double x)
{
    long long result;
    __asm__ volatile("fistpll %0" : "=m"(result) : "t"(x) : "st");
    return result;
}

long long llrint(double x)
{
    return llrintl(x);
}

long long llrintf(float x)
{
    return llrintl(x);
}
