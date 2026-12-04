// SPDX-License-Identifier: MIT

#ifndef XBDK_CXX_EXCEPTION_H
#define XBDK_CXX_EXCEPTION_H

#include <excpt.h>

// These layouts describe the absolute-pointer metadata Clang emits for x86.
struct CxxType {
    const void *vtable;
    void *spare;
    char name[1];
};

struct CxxCatchableType {
    unsigned int flags;
    const CxxType *type;
    int member_offset;
    int vbtable_offset;
    int vbase_offset;
    int size;
    void *copy;
};

struct CxxCatchableTypes {
    int count;
    const CxxCatchableType *types[1];
};

struct CxxThrowInfo {
    unsigned int flags;
    void *destroy;
    void *forward;
    const CxxCatchableTypes *types;
};

struct CxxStoredException {
    unsigned int references;
    bool permanent;
    const CxxThrowInfo *info;
    void *object;
};

struct CxxExceptionSource {
    const CxxThrowInfo *info;
    const void *object;
    CxxStoredException *stored;
};

CxxExceptionSource cxx_current_exception();
void cxx_copy_exception(CxxStoredException *stored, const void *object);
void cxx_retain_exception(CxxStoredException *stored);
void cxx_release_exception(CxxStoredException *stored);
[[noreturn]] void cxx_rethrow_exception(CxxStoredException *stored);
int cxx_uncaught_exceptions();

extern "C" [[noreturn]] void __cdecl __std_terminate();

#endif
