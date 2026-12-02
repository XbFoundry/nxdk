// SPDX-License-Identifier: MIT

#ifndef NXDK_ENTROPY_H
#define NXDK_ENTROPY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Maximum number of bytes accepted by getentropy(). */
#define NXDK_GETENTROPY_MAX 256

  /**
   * Fill the entire buffer from a cryptographically secure source.
   *
   * Calls may run concurrently. Return 0 only after writing all requested
   * bytes and a nonzero value when the source is unavailable or fails.
   */
  typedef int (*nx_entropy_source_t)(void *buffer, size_t length);

  /**
   * Install the application's process-wide entropy source.
   *
   * Install a source before initializing cryptographic libraries. The source
   * must remain callable for the lifetime of the application. Installing the
   * same source again succeeds. Returns -1 and sets errno to EINVAL for NULL
   * or EBUSY if another source was already installed.
   */
  int nxSetEntropySource(nx_entropy_source_t source);

  /**
   * Fill up to NXDK_GETENTROPY_MAX bytes with cryptographic entropy.
   *
   * A zero-length request succeeds without accessing the buffer. Returns -1
   * with EFAULT for a NULL buffer, EIO for an oversized request or a source
   * failure, or ENOSYS if the application has not installed a source. Clears
   * the output if a source reports failure after it was called.
   */
  int getentropy(void *buffer, size_t length);

#ifdef __cplusplus
}
#endif

#endif
