// SPDX-License-Identifier: MIT

#include <excpt.h>

int check_c_seh(void)
{
    const DWORD code = 0xe0424242;
    EXCEPTION_RECORD record = {.ExceptionCode = code, .ExceptionFlags = EXCEPTION_NONCONTINUABLE};
    int cleaned = 0;
    __try {
        __try {
            RtlRaiseException(&record);
        } __finally {
            cleaned = 1;
        }
    } __except (GetExceptionCode() == code ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return cleaned;
    }
    return 0;
}
