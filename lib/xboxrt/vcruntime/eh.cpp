// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2020 Stefan Schmidt

#include "cxx_exception.h"

#include <eh.h>
#include <stdlib.h>

namespace {

terminate_handler terminate_callback = abort;
unexpected_handler unexpected_callback = __std_terminate;

} // namespace

extern "C" {

terminate_handler __cdecl set_terminate(terminate_handler handler) throw()
{
    return __atomic_exchange_n(&terminate_callback, handler ? handler : abort, __ATOMIC_ACQ_REL);
}

terminate_handler __cdecl _get_terminate()
{
    return __atomic_load_n(&terminate_callback, __ATOMIC_ACQUIRE);
}

unexpected_handler __cdecl set_unexpected(unexpected_handler handler) throw()
{
    return __atomic_exchange_n(&unexpected_callback, handler ? handler : __std_terminate, __ATOMIC_ACQ_REL);
}

unexpected_handler __cdecl _get_unexpected()
{
    return __atomic_load_n(&unexpected_callback, __ATOMIC_ACQUIRE);
}

int __cdecl __uncaught_exceptions()
{
    return cxx_uncaught_exceptions();
}

[[noreturn]] void __cdecl __std_terminate()
{
    _get_terminate()();
    abort();
    __builtin_unreachable();
}
}
