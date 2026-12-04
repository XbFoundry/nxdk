// SPDX-License-Identifier: MIT

// Compile the JSON number parser privately so applications can use their own yyjson.
#define yyjson_api static
#define YYJSON_DISABLE_INCR_READER 1
#define YYJSON_DISABLE_UTILS 1
#include "yyjson.h"

// XBDK uses the Windows ABI with standard C file I/O.
#undef YYJSON_MSC_VER
#define YYJSON_MSC_VER 0
#include "yyjson.c"

double cxxmcp_xbox_parse_number(const char *text, char **end)
{
    yyjson_val value;
    const char *limit = yyjson_read_number(text, &value, YYJSON_READ_ALLOW_INF_AND_NAN, NULL, NULL);
    *end = (char *)(limit ? limit : text);
    return limit ? yyjson_get_num(&value) : 0.0;
}
