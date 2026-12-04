// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2020 Stefan Schmidt

#include "cxx_exception.h"

#include <exception>
#include <stdint.h>
#include <stdlib.h>

namespace {

// The Microsoft ABI reserves two pointer-sized fields in std::exception_ptr.
struct ExceptionPtr {
    CxxStoredException *exception;
    void *reserved;
};

void replace_exception(ExceptionPtr *pointer, CxxStoredException *exception)
{
    auto *previous = pointer->exception;
    pointer->exception = exception;
    cxx_release_exception(previous);
}

thread_local unsigned int capture_depth;

template <typename Error>
CxxStoredException *permanent_exception()
{
    static Error object;
    static CxxStoredException stored = {
        0, true, static_cast<const CxxThrowInfo *>(__GetExceptionInfo(object)), &object};
    return &stored;
}

CxxStoredException *capture(const CxxExceptionSource &source)
{
    if (source.stored) {
        cxx_retain_exception(source.stored);
        return source.stored;
    }
    if (!source.info) {
        return nullptr;
    }

    const auto *type = source.info->types->types[0];
    const size_t size = type->size;
    // The original address and sizeof(T) are both multiples of alignof(T).
    const uintptr_t alignment_bits = reinterpret_cast<uintptr_t>(source.object) | size;
    const size_t alignment = alignment_bits & (~alignment_bits + 1u);
    if (!alignment || size > SIZE_MAX - sizeof(CxxStoredException) - alignment) {
        return permanent_exception<std::bad_alloc>();
    }
    auto *stored = static_cast<CxxStoredException *>(malloc(sizeof(CxxStoredException) + alignment - 1 + size));
    if (!stored) {
        return permanent_exception<std::bad_alloc>();
    }
    const uintptr_t base = reinterpret_cast<uintptr_t>(stored + 1);
    auto *object = reinterpret_cast<void *>((base + alignment - 1) & ~(alignment - 1));
    *stored = {1, false, source.info, object};
    ++capture_depth;
    try {
        cxx_copy_exception(stored, source.object);
    } catch (...) {
        free(stored);
        // Capturing the copy constructor's own exception may also fail.
        stored = capture_depth == 1 ? capture(cxx_current_exception()) : permanent_exception<std::bad_exception>();
    }
    --capture_depth;
    return stored;
}

} // namespace

void __cdecl __ExceptionPtrCreate(void *output)
{
    *static_cast<ExceptionPtr *>(output) = {};
}

void __cdecl __ExceptionPtrDestroy(void *pointer)
{
    cxx_release_exception(static_cast<ExceptionPtr *>(pointer)->exception);
}

void __cdecl __ExceptionPtrCopy(void *output, const void *source)
{
    const auto value = *static_cast<const ExceptionPtr *>(source);
    cxx_retain_exception(value.exception);
    *static_cast<ExceptionPtr *>(output) = value;
}

void __cdecl __ExceptionPtrAssign(void *output, const void *source)
{
    auto *exception = static_cast<const ExceptionPtr *>(source)->exception;
    cxx_retain_exception(exception);
    replace_exception(static_cast<ExceptionPtr *>(output), exception);
}

bool __cdecl __ExceptionPtrCompare(const void *left, const void *right)
{
    return static_cast<const ExceptionPtr *>(left)->exception == static_cast<const ExceptionPtr *>(right)->exception;
}

bool __cdecl __ExceptionPtrToBool(const void *pointer)
{
    return static_cast<const ExceptionPtr *>(pointer)->exception != nullptr;
}

void __cdecl __ExceptionPtrSwap(void *left, void *right)
{
    const auto old_left = *static_cast<ExceptionPtr *>(left);
    *static_cast<ExceptionPtr *>(left) = *static_cast<ExceptionPtr *>(right);
    *static_cast<ExceptionPtr *>(right) = old_left;
}

void __cdecl __ExceptionPtrCurrentException(void *output)
{
    replace_exception(static_cast<ExceptionPtr *>(output), capture(cxx_current_exception()));
}

[[noreturn]] void __cdecl __ExceptionPtrRethrow(const void *pointer)
{
    cxx_rethrow_exception(static_cast<const ExceptionPtr *>(pointer)->exception);
}

void __cdecl __ExceptionPtrCopyException(void *output, const void *object, const void *info)
{
    replace_exception(static_cast<ExceptionPtr *>(output),
                      capture({static_cast<const CxxThrowInfo *>(info), object, nullptr}));
}
