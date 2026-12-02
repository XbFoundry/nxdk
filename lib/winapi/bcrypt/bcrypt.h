// SPDX-License-Identifier: MIT

#ifndef XBDK_BCRYPT_H
#define XBDK_BCRYPT_H

#include <windef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef PVOID BCRYPT_ALG_HANDLE;

#define BCRYPT_RNG_USE_ENTROPY_IN_BUFFER 0x00000001
#define BCRYPT_USE_SYSTEM_PREFERRED_RNG  0x00000002
#define BCRYPT_SUCCESS(status)           ((NTSTATUS)(status) >= 0)

/**
 * Fill a non-NULL buffer with bytes from the SDK entropy source. Pass NULL
 * for algorithm and set BCRYPT_USE_SYSTEM_PREFERRED_RNG. The optional
 * BCRYPT_RNG_USE_ENTROPY_IN_BUFFER flag is ignored.
 *
 * Returns STATUS_UNSUCCESSFUL and clears the output if an entropy request
 * fails. Install a cryptographically secure source with nxSetEntropySource()
 * before making a nonempty request.
 */
NTSTATUS WINAPI BCryptGenRandom (BCRYPT_ALG_HANDLE algorithm, PUCHAR buffer, ULONG length, ULONG flags);

#ifdef __cplusplus
}
#endif

#endif
