#ifndef OPENSSL_NXDK_COMPAT_H
#define OPENSSL_NXDK_COMPAT_H

#define __STDC_WANT_LIB_EXT1__ 1
#include "unistd.h"

#include <string.h>
#include <sys/types.h>
#include <threads.h>
#include <windows.h>

#define NO_SYSLOG 1
#define RIO_POLL_METHOD RIO_POLL_METHOD_NONE
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#define nanosleep thrd_sleep
#define _exit _Exit

#endif
