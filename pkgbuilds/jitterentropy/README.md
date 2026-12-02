# jitterentropy

This package provides an opt-in CPU timing jitter collector and a callback for
the SDK's `getentropy()` API. The collector is built in upstream's freestanding
mode and runs its startup and continuous health checks. Availability and entropy
quality depend on the target's timer and execution environment.

This port is experimental. Validate the raw noise source on original Xbox
hardware and separately in each emulator environment before using it to seed
cryptography. A passing xemu smoke test checks the code path and health tests
under that configuration. It does not establish the entropy rate of the source.

## CMake

Install `jitterentropy` and use the installed XBDK CMake toolchain.

```cmake
find_package(JitterEntropy CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE JitterEntropy::JitterEntropy)
```

## Use with OpenSSL

Install `jitterentropy` and `openssl`, then add both modules to your Xbox build.
For Makefile projects, add `jitterentropy openssl` to `NXDK_PACKAGES`.
After validating the source for your target, register the callback before any
use of OpenSSL and verify that it can generate random bytes.

```c
#include <nxdk/entropy.h>
#include <nxdk/jitterentropy.h>
#include <openssl/rand.h>

int initialize_crypto(void)
{
    unsigned char probe;
    return nxSetEntropySource(nxJitterEntropy) == 0 &&
           RAND_bytes(&probe, sizeof(probe)) == 1;
}
```

The callback initializes lazily and serializes access to its process-wide
collector. If initialization or a read fails, it clears the requested output
and reports failure to `getentropy()`. Restart the application after a source
failure. OpenSSL continues to accept applications' own entropy callbacks.

See the [upstream testing and entropy rate guidance](https://github.com/smuellerDD/jitterentropy-library/blob/fbbe36ed459a9f4eeb6caecfe66efe581a638fba/README.md#testing-and-entropy-rate-validation)
for evaluating a target.
