// SPDX-License-Identifier: MIT

#ifndef XBOX_JSON_NUMBER_H
#define XBOX_JSON_NUMBER_H

#include <stddef.h>

double xbox_json_read_number(const char *text, char **end);
int xbox_json_write_number(double number, char *buffer, size_t capacity);

#endif
