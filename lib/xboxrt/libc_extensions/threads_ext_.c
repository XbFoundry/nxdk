// SPDX-License-Identifier: MIT

#include <stdlib.h>
#include <threads.h>
#include <windows.h>

struct c11_thread_start {
    thrd_start_t function;
    void *argument;
};

static DWORD __stdcall run_c11_thread(LPVOID argument)
{
    const struct c11_thread_start start = *(const struct c11_thread_start *)argument;
    free(argument);
    return (DWORD)start.function(start.argument);
}

int thrd_create(thrd_t *thread, thrd_start_t function, void *argument)
{
    if (thread == NULL) {
        return thrd_error;
    }

    struct c11_thread_start *start = malloc(sizeof(*start));
    if (start == NULL) {
        return thrd_nomem;
    }
    start->function = function;
    start->argument = argument;

    *thread = CreateThread(NULL, 0, run_c11_thread, start, 0, NULL);
    if (*thread == NULL) {
        free(start);
        return thrd_error;
    }
    return thrd_success;
}

_Noreturn void thrd_exit(int result)
{
    ExitThread((DWORD)result);
    __builtin_unreachable();
}
