// SPDX-License-Identifier: MIT

#include "bcrypt.h"

#include <nxdk/entropy.h>
#include <winbase.h>
#include <xboxkrnl/ntstatus.h>

NTSTATUS WINAPI BCryptGenRandom (BCRYPT_ALG_HANDLE algorithm, PUCHAR buffer, ULONG length, ULONG flags)
{
    if (!(flags & BCRYPT_USE_SYSTEM_PREFERRED_RNG)) {
        return STATUS_INVALID_HANDLE;
    }

    const ULONG supported_flags = BCRYPT_USE_SYSTEM_PREFERRED_RNG | BCRYPT_RNG_USE_ENTROPY_IN_BUFFER;
    if (algorithm != NULL || buffer == NULL || (flags & ~supported_flags)) {
        return STATUS_INVALID_PARAMETER;
    }

    for (ULONG offset = 0; offset < length;) {
        ULONG remaining = length - offset;
        ULONG chunk = remaining > NXDK_GETENTROPY_MAX ? NXDK_GETENTROPY_MAX : remaining;
        if (getentropy(buffer + offset, chunk) != 0) {
            SecureZeroMemory(buffer, length);
            return STATUS_UNSUCCESSFUL;
        }
        offset += chunk;
    }

    return STATUS_SUCCESS;
}
