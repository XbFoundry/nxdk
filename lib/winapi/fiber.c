// SPDX-License-Identifier: MIT

// SPDX-FileCopyrightText: 2019-2022 Stefan Schmidt

#include <assert.h>
#include <stdint.h>
#include <threads.h>
#include <windows.h>

// Each thread gets a node to keep track of its FLS data.
// Threads must register themselves, so their FLS nodes can be put into a list
// for proper handling of destructors.
typedef struct fls_node_t_
{
    LIST_ENTRY listEntry;
    PVOID slots[FLS_MAXIMUM_AVAILABLE];
} fls_node_t;

static CRITICAL_SECTION fls_lock;
static thread_local fls_node_t fls_node;
static LIST_ENTRY fls_nodes_list;
static uint32_t fls_bitmap[FLS_MAXIMUM_AVAILABLE / 32];
static uint32_t fls_releasing[FLS_MAXIMUM_AVAILABLE / 32];
static PFLS_CALLBACK_FUNCTION fls_dtors[FLS_MAXIMUM_AVAILABLE];

// Gets run by the CRT on startup.
static __cdecl VOID fls_init (VOID)
{
    InitializeCriticalSection(&fls_lock);
    InitializeListHead(&fls_nodes_list);
    // Register the startup thread alongside the workers registered by CreateThread.
    InsertTailList(&fls_nodes_list, &fls_node.listEntry);
}
#pragma comment(linker, "/include:___fls_init_p")
__attribute__((section(".CRT$XXT"))) void(__cdecl *const __fls_init_p)(void) = fls_init;

VOID fls_register_thread (VOID)
{
    EnterCriticalSection(&fls_lock);
    InsertTailList(&fls_nodes_list, &fls_node.listEntry);
    LeaveCriticalSection(&fls_lock);
}

VOID fls_unregister_thread (VOID)
{
    EnterCriticalSection(&fls_lock);

    RemoveEntryList(&fls_node.listEntry);

    // If this thread used FLS, we need to run destructors to clean up
    for (DWORD dwFlsIndex = 0; dwFlsIndex < FLS_MAXIMUM_AVAILABLE; dwFlsIndex++) {
        // If all 32 slots are empty, we skip checking the remaining 31 slots
        if (fls_bitmap[dwFlsIndex / 32] == 0) {
            dwFlsIndex += 31;
            continue;
        }

        if (fls_bitmap[dwFlsIndex / 32] & (UINT32_C(1) << (dwFlsIndex % 32))) {
            // This slot is allocated, if we have data, we must run a destructor
            if (fls_dtors[dwFlsIndex] != NULL && fls_node.slots[dwFlsIndex] != NULL) {
                fls_dtors[dwFlsIndex](fls_node.slots[dwFlsIndex]);
            }
        }
    }

    LeaveCriticalSection(&fls_lock);
}

DWORD FlsAlloc (PFLS_CALLBACK_FUNCTION lpCallback)
{
    DWORD retval = FLS_OUT_OF_INDEXES;

    EnterCriticalSection(&fls_lock);

    for (size_t i = 0; i < (FLS_MAXIMUM_AVAILABLE / 32); i++) {
        const uint32_t unavailable = fls_bitmap[i] | fls_releasing[i];
        if (unavailable == UINT32_MAX) {
            continue;
        }

        unsigned int index = __builtin_ctz(~unavailable);
        fls_bitmap[i] |= UINT32_C(1) << index;
        retval = i * 32 + index;
        fls_dtors[retval] = lpCallback;
        break;
    }

    LeaveCriticalSection(&fls_lock);

    return retval;
}

BOOL FlsFree (DWORD dwFlsIndex)
{
    BOOL retval;

    assert(dwFlsIndex < FLS_MAXIMUM_AVAILABLE);

    EnterCriticalSection(&fls_lock);

    const DWORD word = dwFlsIndex / 32;
    const uint32_t mask = UINT32_C(1) << (dwFlsIndex % 32);
    if (fls_bitmap[word] & mask) {
        fls_bitmap[word] &= ~mask;
        // A destructor can call FlsAlloc while this thread owns fls_lock.
        fls_releasing[word] |= mask;

        const PFLS_CALLBACK_FUNCTION destructor = fls_dtors[dwFlsIndex];
        fls_dtors[dwFlsIndex] = NULL;
        for (PLIST_ENTRY entry = fls_nodes_list.Flink; entry != &fls_nodes_list; entry = entry->Flink) {
            fls_node_t *node = CONTAINING_RECORD(entry, fls_node_t, listEntry);
            if (destructor != NULL && node->slots[dwFlsIndex] != NULL) {
                destructor(node->slots[dwFlsIndex]);
            }
            node->slots[dwFlsIndex] = NULL;
        }

        // An exit callback can free an index after its own thread was unregistered.
        fls_node.slots[dwFlsIndex] = NULL;
        fls_releasing[word] &= ~mask;
        retval = TRUE;
    } else {
        SetLastError(ERROR_INVALID_PARAMETER);
        retval = FALSE;
    }

    LeaveCriticalSection(&fls_lock);

    return retval;
}

PVOID FlsGetValue (DWORD dwFlsIndex)
{
    assert(dwFlsIndex < FLS_MAXIMUM_AVAILABLE);

    if (dwFlsIndex < FLS_MAXIMUM_AVAILABLE) {
        return fls_node.slots[dwFlsIndex];
    }

    SetLastError(ERROR_INVALID_PARAMETER);
    return NULL;
}

BOOL FlsSetValue (DWORD dwFlsIndex, PVOID lpFlsData)
{
    assert(dwFlsIndex < FLS_MAXIMUM_AVAILABLE);

    if (dwFlsIndex < FLS_MAXIMUM_AVAILABLE) {
        fls_node.slots[dwFlsIndex] = lpFlsData;
        return TRUE;
    }

    SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
}
