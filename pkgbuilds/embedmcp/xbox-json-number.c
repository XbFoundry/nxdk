// SPDX-License-Identifier: MIT

#include "xbox-json-number.h"

#include <string.h>

// Compile yyjson privately so applications can link their own version.
#define yyjson_api static
#define YYJSON_DISABLE_INCR_READER 1
#define YYJSON_DISABLE_UTILS 1
#include "yyjson.h"

// XBDK uses the Windows ABI with standard C file I/O.
#undef YYJSON_MSC_VER
#define YYJSON_MSC_VER 0
#include "yyjson.c"

double xbox_json_read_number(const char *text, char **end)
{
    yyjson_val value;
    const char *limit = yyjson_read_number(text, &value, YYJSON_READ_ALLOW_INF_AND_NAN, NULL, NULL);
    *end = (char *)(limit ? limit : text);
    return limit ? yyjson_get_num(&value) : 0.0;
}

int xbox_json_write_number(double number, char *buffer, size_t capacity)
{
    yyjson_val value;
    size_t length;
    yyjson_set_real(&value, number);
    char *encoded = yyjson_val_write_opts(&value, 0, NULL, &length, NULL);
    if (!encoded) {
        return -1;
    }
    if (length >= capacity) {
        free(encoded);
        return -1;
    }
    memcpy(buffer, encoded, length + 1);
    free(encoded);
    return (int)length;
}
