// SPDX-License-Identifier: MIT

#include "entropy.h"

#include <errno.h>
#include <string.h>

static nx_entropy_source_t entropy_source;

int nxSetEntropySource(nx_entropy_source_t source)
{
    if (source == NULL) {
        errno = EINVAL;
        return -1;
    }

    nx_entropy_source_t expected = NULL;
    if (!__atomic_compare_exchange_n(&entropy_source, &expected, source, 0,
                                     __ATOMIC_RELEASE, __ATOMIC_RELAXED) &&
        expected != source) {
        errno = EBUSY;
        return -1;
    }

    return 0;
}

int getentropy(void *buffer, size_t length)
{
    if (length == 0) {
        return 0;
    }
    if (length > NXDK_GETENTROPY_MAX) {
        errno = EIO;
        return -1;
    }
    if (buffer == NULL) {
        errno = EFAULT;
        return -1;
    }

    nx_entropy_source_t source = __atomic_load_n(&entropy_source, __ATOMIC_ACQUIRE);
    if (source == NULL) {
        errno = ENOSYS;
        return -1;
    }
    if (source(buffer, length) != 0) {
        memset(buffer, 0, length);
        errno = EIO;
        return -1;
    }

    return 0;
}
