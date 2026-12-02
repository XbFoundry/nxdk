# BCrypt

The `bcrypt` package provides `<bcrypt.h>`, `bcrypt.lib`, and the `bcrypt`
pkg-config module for code that calls `BCryptGenRandom` with a null algorithm
handle and `BCRYPT_USE_SYSTEM_PREFERRED_RNG`. Link it through
`NXDK_PACKAGES += bcrypt` in an SDK Makefile.

The package builds the SDK's [BCrypt implementation](../../lib/winapi/bcrypt).

Before requesting random bytes, install a cryptographically secure entropy
source with `nxSetEntropySource()`. The [jitterentropy package](../jitterentropy/)
provides one option. The call returns `STATUS_UNSUCCESSFUL` and clears the
output if entropy is unavailable or the source fails. A zero-byte request
with a non-null buffer succeeds without a source.

The package covers the system-preferred RNG call. The optional
`BCRYPT_RNG_USE_ENTROPY_IN_BUFFER` flag is ignored, as on Windows 8 and later.
Algorithm providers and other CNG operations are outside this package's scope.
