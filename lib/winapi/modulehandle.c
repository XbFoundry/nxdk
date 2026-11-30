// SPDX-License-Identifier: MIT

#include <libloaderapi.h>
#include <winbase.h>
#include <winerror.h>

#include <stddef.h>

HMODULE GetModuleHandleA (LPCSTR lpModuleName)
{
    // The Xbox loader maps a single XBE and has no named libraries.
    if (lpModuleName == NULL) {
        return (HMODULE)CURRENT_XBE_HEADER;
    }

    SetLastError(ERROR_MOD_NOT_FOUND);
    return NULL;
}
