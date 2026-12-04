// SPDX-License-Identifier: MIT

#include "hal/platform_hal.h"

#include <stdlib.h>

static const mcp_platform_hal_t xbox_platform = {
    .platform_name = "Xbox",
    .version = "1.0",
    .capabilities = {.has_dynamic_memory = true},
    .memory = {.alloc = malloc, .realloc = realloc, .free = free},
};

const mcp_platform_hal_t *mcp_platform_get_hal(void)
{
    return &xbox_platform;
}

int mcp_platform_init(void)
{
    return 0;
}

void mcp_platform_cleanup(void)
{
}
