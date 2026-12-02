// SPDX-License-Identifier: MIT

#ifndef NXDK_JITTERENTROPY_H
#define NXDK_JITTERENTROPY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

  /**
   * Read from a shared CPU jitter collector for use with nxSetEntropySource().
   *
   * The first request initializes the collector. The caller must validate
   * the timer and noise source on its target before relying on this provider.
   * Requests can run concurrently and are serialized around the collector.
   * Requests up to NXDK_GETENTROPY_MAX bytes return 0 when filled. A zero-length
   * request also succeeds. Invalid requests and collector failures return -1.
   * A collector failure clears the requested output and disables the provider
   * for the rest of the process.
   */
  int nxJitterEntropy(void *buffer, size_t length);

#ifdef __cplusplus
}
#endif

#endif
