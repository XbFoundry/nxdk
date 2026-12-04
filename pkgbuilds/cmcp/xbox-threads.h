// SPDX-License-Identifier: MIT

#ifndef CMCP_XBOX_THREADS_H
#define CMCP_XBOX_THREADS_H

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>

typedef HANDLE pthread_t;
typedef SRWLOCK pthread_mutex_t;
typedef INIT_ONCE pthread_once_t;

enum { CLOCK_REALTIME,
       CLOCK_MONOTONIC };
typedef int pthread_condattr_t;

typedef struct {
    CONDITION_VARIABLE condition;
    int clock;
} pthread_cond_t;

#define PTHREAD_MUTEX_INITIALIZER SRWLOCK_INIT
#define PTHREAD_ONCE_INIT INIT_ONCE_STATIC_INIT

static inline int clock_gettime(int clock, struct timespec *time)
{
    if (clock == CLOCK_REALTIME) {
        return timespec_get(time, TIME_UTC) == TIME_UTC ? 0 : -1;
    }
    uint64_t ticks = KeQueryInterruptTime();
    time->tv_sec = ticks / 10000000;
    time->tv_nsec = ticks % 10000000 * 100;
    return 0;
}

static inline int pthread_mutex_init(pthread_mutex_t *mutex, const void *attributes)
{
    (void)attributes;
    InitializeSRWLock(mutex);
    return 0;
}

static inline int pthread_mutex_destroy(pthread_mutex_t *mutex)
{
    (void)mutex;
    return 0;
}

static inline int pthread_mutex_lock(pthread_mutex_t *mutex)
{
    AcquireSRWLockExclusive(mutex);
    return 0;
}

static inline int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
    ReleaseSRWLockExclusive(mutex);
    return 0;
}

static inline BOOL CALLBACK cmcp_xbox_once(PINIT_ONCE once, PVOID parameter, PVOID *result)
{
    (void)once;
    (void)result;
    void (*callback)(void) = parameter;
    callback();
    return TRUE;
}

static inline int pthread_once(pthread_once_t *once, void (*callback)(void))
{
    return InitOnceExecuteOnce(once, cmcp_xbox_once, callback, NULL) ? 0 : EINVAL;
}

static inline int pthread_condattr_init(pthread_condattr_t *attribute)
{
    *attribute = CLOCK_REALTIME;
    return 0;
}

static inline int pthread_condattr_setclock(pthread_condattr_t *attribute, int clock)
{
    *attribute = clock;
    return 0;
}

static inline int pthread_condattr_destroy(pthread_condattr_t *attribute)
{
    (void)attribute;
    return 0;
}

static inline int pthread_cond_init(pthread_cond_t *condition, const pthread_condattr_t *attribute)
{
    InitializeConditionVariable(&condition->condition);
    condition->clock = attribute ? *attribute : CLOCK_REALTIME;
    return 0;
}

static inline int pthread_cond_destroy(pthread_cond_t *condition)
{
    UninitializeConditionVariable(&condition->condition);
    return 0;
}

static inline int pthread_cond_signal(pthread_cond_t *condition)
{
    WakeConditionVariable(&condition->condition);
    return 0;
}

static inline int pthread_cond_broadcast(pthread_cond_t *condition)
{
    WakeAllConditionVariable(&condition->condition);
    return 0;
}

static inline int pthread_cond_wait(pthread_cond_t *condition, pthread_mutex_t *mutex)
{
    return SleepConditionVariableSRW(&condition->condition, mutex, INFINITE, 0) ? 0 : EINVAL;
}

static inline int pthread_cond_timedwait(pthread_cond_t *condition, pthread_mutex_t *mutex,
                                         const struct timespec *deadline)
{
    struct timespec now;
    if (clock_gettime(condition->clock, &now)) {
        return EINVAL;
    }
    int64_t remaining = ((int64_t)deadline->tv_sec - now.tv_sec) * 1000000000 +
                        ((int64_t)deadline->tv_nsec - now.tv_nsec);
    if (remaining <= 0) {
        return ETIMEDOUT;
    }
    uint64_t milliseconds = (remaining + 999999) / 1000000;
    DWORD timeout = milliseconds < INFINITE ? (DWORD)milliseconds : INFINITE - 1;
    if (SleepConditionVariableSRW(&condition->condition, mutex, timeout, 0)) {
        return 0;
    }
    return GetLastError() == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
}

typedef struct {
    void *(*function)(void *);
    void *argument;
} CmcpXboxThread;

static inline DWORD WINAPI cmcp_xbox_thread(void *argument)
{
    CmcpXboxThread *start = argument;
    CmcpXboxThread info = *start;
    free(start);
    info.function(info.argument);
    return 0;
}

static inline int pthread_create(pthread_t *thread, const void *attribute, void *(*function)(void *), void *argument)
{
    (void)attribute;
    CmcpXboxThread *start = malloc(sizeof(*start));
    if (!start) {
        return ENOMEM;
    }
    *start = (CmcpXboxThread){function, argument};
    *thread = CreateThread(NULL, 0, cmcp_xbox_thread, start, 0, NULL);
    if (!*thread) {
        free(start);
        return EAGAIN;
    }
    return 0;
}

static inline int pthread_join(pthread_t thread, void **result)
{
    (void)result;
    if (WaitForSingleObject(thread, INFINITE) != WAIT_OBJECT_0) {
        return EINVAL;
    }
    return CloseHandle(thread) ? 0 : EINVAL;
}

#endif
