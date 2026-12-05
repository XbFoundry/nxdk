// SPDX-License-Identifier: MIT

#pragma once

#include <string>

// Return a screen message on failure. Keep the active token if saving fails.
const char *load_or_create_token(std::string &token);
const char *regenerate_token(std::string &token);
