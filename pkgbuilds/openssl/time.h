#ifndef OPENSSL_NXDK_SYS_TIME_H
#define OPENSSL_NXDK_SYS_TIME_H

#include <errno.h>
#include <stdint.h>
#include <time.h>
#include <windows.h>

struct timeval {
    time_t tv_sec;
    long tv_usec;
};

static inline int gettimeofday(struct timeval *result, void *timezone)
{
    FILETIME clock;
    uint64_t ticks;
    (void)timezone;
    GetSystemTimeAsFileTime(&clock);
    ticks = ((uint64_t)clock.dwHighDateTime << 32) | clock.dwLowDateTime;
    if (ticks < UINT64_C(116444736000000000)) {
        errno = EOVERFLOW;
        return -1;
    }
    ticks -= UINT64_C(116444736000000000);
    result->tv_sec = ticks / 10000000;
    result->tv_usec = (ticks % 10000000) / 10;
    return 0;
}

#endif
