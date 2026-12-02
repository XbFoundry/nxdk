#ifndef OPENSSL_NXDK_UNISTD_H
#define OPENSSL_NXDK_UNISTD_H

/* NXDK runs one application without separate user identities or fork. */
static inline int getpid(void) {
  return 1;
}

static inline unsigned int getuid(void) {
  return 0;
}

static inline unsigned int geteuid(void) {
  return getuid();
}

static inline unsigned int getgid(void) {
  return 0;
}

static inline unsigned int getegid(void) {
  return getgid();
}

#endif
