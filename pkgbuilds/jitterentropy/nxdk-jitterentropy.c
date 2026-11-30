// SPDX-License-Identifier: MIT

#include "nxdk-jitterentropy.h"

#include <stdbool.h>
#include <string.h>
#include <threads.h>

#include <jitterentropy.h>
#include <nxdk/entropy.h>

static once_flag initialize_once = ONCE_FLAG_INIT;
static mtx_t collector_lock;
static bool lock_ready;
static struct rand_data *collector;

/** Initialize the process-wide collector and run upstream startup checks. */
static void initialize_collector(void)
{
    lock_ready = mtx_init(&collector_lock, mtx_plain) == thrd_success;
    if (lock_ready && jent_entropy_init_ex(0, JENT_FORCE_FIPS) == 0) {
        collector = jent_entropy_collector_alloc(0, JENT_FORCE_FIPS);
    }
}

int nxJitterEntropy(void *buffer, size_t length)
{
    if (length == 0) {
        return 0;
    }
    if (buffer == NULL || length > NXDK_GETENTROPY_MAX) {
        return -1;
    }

    call_once(&initialize_once, initialize_collector);
    bool filled = false;
    if (lock_ready && mtx_lock(&collector_lock) == thrd_success) {
        if (collector != NULL) {
            filled = jent_read_entropy(collector, buffer, length) == (ssize_t)length;
            if (!filled) {
                jent_entropy_collector_free(collector);
                collector = NULL;
            }
        }
        mtx_unlock(&collector_lock);
    }

    if (!filled) {
        memset(buffer, 0, length);
        return -1;
    }
    return 0;
}
