// SPDX-License-Identifier: MIT

#include <exception>

void throw_across_frame(int &unwound)
{
    struct Guard {
        int &unwound;
        ~Guard() { unwound = std::uncaught_exceptions(); }
    } guard{unwound};
    throw 42;
}
