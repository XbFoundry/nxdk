// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2021 Stefan Schmidt

#include "cxx_exception.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace {

constexpr ULONG exception_code = 0xe06d7363;
constexpr ULONG metadata_version = 0x19930522;
constexpr unsigned int exception_unwind = EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND;
constexpr unsigned int simple_type = 1;
constexpr unsigned int by_reference_only = 2;
constexpr unsigned int has_virtual_bases = 4;
constexpr unsigned int catch_cv_mask = 3;
constexpr unsigned int catch_reference = 8;

struct UnwindEntry {
    int next;
    void *cleanup;
};

struct CatchHandler {
    unsigned int flags;
    const CxxType *type;
    int object_offset;
    void *funclet;
};

struct TryBlock {
    int first;
    int last;
    int last_catch;
    int count;
    const CatchHandler *handlers;
};

struct FunctionInfo {
    unsigned int version;
    int states;
    const UnwindEntry *unwind;
    unsigned int try_count;
    const TryBlock *tries;
    unsigned int ip_count;
    const void *ips;
    const void *exception_specification;
    unsigned int flags;
};

struct FunctionFrame {
    EXCEPTION_REGISTRATION registration;
    int state;
    uintptr_t ebp;
};

struct Thrown {
    const CxxThrowInfo *info;
    void *object;
    CxxStoredException *stored;
    unsigned int catches;
    bool propagating;
};

struct CatchFrame {
    EXCEPTION_REGISTRATION registration;
    CatchFrame *previous;
    FunctionFrame *function;
    const FunctionInfo *info;
    const TryBlock *block;
    Thrown *exception;
    uintptr_t saved_stack;
    void *converted_pointer;
};

static_assert(offsetof(FunctionFrame, ebp) == 12, "The frame pointer must follow the x86 registration and state");
static_assert(sizeof(FunctionInfo) == 36, "x86 function metadata has nine words");
static_assert(sizeof(CxxCatchableType) == 28, "x86 catchable type metadata has seven words");
static_assert(sizeof(uintptr_t) == sizeof(ULONG_PTR), "Xbox exception record parameters must hold a native pointer");

thread_local CatchFrame *active_catch;
thread_local int uncaught;

extern "C" void *xbdkCxxCallFunclet(void *funclet, uintptr_t *base);
extern "C" void xbdkCxxUnwind(EXCEPTION_REGISTRATION *target, EXCEPTION_RECORD *record);
extern "C" [[noreturn]] void xbdkCxxResume(void *address, uintptr_t *base, uintptr_t stack);

uintptr_t &saved_stack(FunctionFrame *frame)
{
    return reinterpret_cast<uintptr_t *>(frame)[-1];
}

EXCEPTION_REGISTRATION *registration_head()
{
    EXCEPTION_REGISTRATION *frame;
    asm volatile("movl %%fs:0, %0" : "=r"(frame)::"memory");
    return frame;
}

void register_head(EXCEPTION_REGISTRATION *frame)
{
    asm volatile("movl %0, %%fs:0" ::"r"(frame) : "memory");
}

void destroy_object(void *object, const CxxThrowInfo *info)
{
    if (info->destroy) {
        reinterpret_cast<void(__thiscall *)(void *)>(info->destroy)(object);
    }
}

void copy_object(void *destination, const void *source, const CxxCatchableType *type)
{
    if (!type->copy || (type->flags & simple_type)) {
        memmove(destination, source, type->size);
    } else if (type->flags & has_virtual_bases) {
        reinterpret_cast<void(__thiscall *)(void *, const void *, int)>(type->copy)(destination, source, 1);
    } else {
        reinterpret_cast<void(__thiscall *)(void *, const void *)>(type->copy)(destination, source);
    }
}

void *adjust_object(void *object, const CxxCatchableType *type)
{
    if (!object) {
        return nullptr;
    }
    auto *address = static_cast<char *>(object);
    if (type->vbtable_offset >= 0) {
        address += type->vbtable_offset;
        const char *table = *reinterpret_cast<const char **>(address);
        address += *reinterpret_cast<const int *>(table + type->vbase_offset);
    }
    return address + type->member_offset;
}

bool type_matches(const CxxType *left, const CxxType *right)
{
    return left == right || strcmp(left->name, right->name) == 0;
}

const CxxCatchableType *find_type(const CatchHandler &handler, const CxxThrowInfo *exception)
{
    if ((exception->flags & catch_cv_mask & ~handler.flags) != 0) {
        return nullptr;
    }
    for (int i = 0; i < exception->types->count; ++i) {
        const auto *type = exception->types->types[i];
        if (type_matches(type->type, handler.type) &&
            (!(type->flags & by_reference_only) || (handler.flags & catch_reference))) {
            return type;
        }
    }
    return nullptr;
}

void init_catch_object(CatchFrame &frame, const CatchHandler &handler, const CxxCatchableType *type)
{
    if (!type || !handler.object_offset) {
        return;
    }
    void *object = frame.exception->object;
    // The offset identifies a compiler-allocated stack slot in the parent frame.
    const auto parent_frame = reinterpret_cast<uintptr_t>(&frame.function->ebp);
    auto *destination = reinterpret_cast<void *>(parent_frame + static_cast<uintptr_t>(handler.object_offset));
    if (type->flags & simple_type) {
        // Pointer conversions adjust the pointee. The throw's first type is the exact type.
        if (type->size == sizeof(void *) &&
            !type_matches(type->type, frame.exception->info->types->types[0]->type)) {
            frame.converted_pointer = adjust_object(*static_cast<void **>(object), type);
            object = &frame.converted_pointer;
        }
    } else {
        object = adjust_object(object, type);
    }
    if (handler.flags & catch_reference) {
        *reinterpret_cast<void **>(destination) = object;
    } else {
        copy_object(destination, object, type);
    }
}

void initialize_handler(CatchFrame &frame, const CatchHandler &handler, const CxxCatchableType *type)
{
    __try {
        init_catch_object(frame, handler, type);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        // The catch parameter constructor must complete before the handler starts.
        __std_terminate();
    }
}

void unwind_to(FunctionFrame *frame, const FunctionInfo *info, int target)
{
    while (frame->state != target) {
        const int state = frame->state;
        if (state < 0 || state >= info->states) {
            __std_terminate();
        }
        const auto &entry = info->unwind[state];
        frame->state = entry.next;
        if (entry.cleanup) {
            xbdkCxxCallFunclet(entry.cleanup, &frame->ebp);
        }
    }
}

void leave_catch(CatchFrame *frame)
{
    active_catch = frame->previous;
    saved_stack(frame->function) = frame->saved_stack;
    auto *exception = frame->exception;
    if (--exception->catches == 0 && !exception->propagating) {
        if (exception->stored) {
            cxx_release_exception(exception->stored);
        } else {
            destroy_object(exception->object, exception->info);
        }
    }
}

Thrown *get_exception(const EXCEPTION_RECORD *record)
{
    if (record->ExceptionCode != exception_code || record->NumberParameters != 4 ||
        record->ExceptionInformation[0] != metadata_version) {
        return nullptr;
    }
    return reinterpret_cast<Thrown *>(record->ExceptionInformation[3]);
}

int dispatch(EXCEPTION_RECORD *record, FunctionFrame *frame, const FunctionInfo *info, CatchFrame *scope);

int __cdecl catch_frame_handler(EXCEPTION_RECORD *record, EXCEPTION_REGISTRATION *registration, CONTEXT *, void *)
{
    auto *frame = reinterpret_cast<CatchFrame *>(registration);
    if (record->ExceptionFlags & exception_unwind) {
        const int outside = frame->info->unwind[frame->block->last + 1].next;
        unwind_to(frame->function, frame->info, outside);
        leave_catch(frame);
        return ExceptionContinueSearch;
    }
    return dispatch(record, frame->function, frame->info, frame);
}

[[noreturn]] void enter_catch(EXCEPTION_RECORD *record, FunctionFrame *frame, const FunctionInfo *info,
                              CatchFrame *scope, Thrown *exception, const TryBlock *block,
                              const CatchHandler &handler, const CxxCatchableType *type)
{
    CatchFrame catch_frame = {};
    catch_frame.function = frame;
    catch_frame.info = info;
    catch_frame.block = block;
    catch_frame.exception = exception;
    ++exception->catches;

    // Unwind the stack first, keeping any enclosing catch that owns the target.
    xbdkCxxUnwind(scope ? &scope->registration : &frame->registration, record);
    unwind_to(frame, info, block->first);
    catch_frame.saved_stack = saved_stack(frame);
    frame->state = block->last + 1;

    catch_frame.previous = active_catch;
    catch_frame.registration.prev = registration_head();
    catch_frame.registration.handler = reinterpret_cast<void *>(catch_frame_handler);
    active_catch = &catch_frame;
    register_head(&catch_frame.registration);
    initialize_handler(catch_frame, handler, type);
    exception->propagating = false;
    --uncaught;

    const auto continuation = xbdkCxxCallFunclet(handler.funclet, &frame->ebp);
    register_head(catch_frame.registration.prev);
    leave_catch(&catch_frame);
    xbdkCxxResume(continuation, &frame->ebp, catch_frame.saved_stack);
}

int dispatch(EXCEPTION_RECORD *record, FunctionFrame *frame, const FunctionInfo *info, CatchFrame *scope)
{
    Thrown *exception = get_exception(record);
    if (!exception) {
        return ExceptionContinueSearch;
    }

    // Clang emits the inner try blocks first. A synthetic registration searches
    // the tries inside its catch before search continues to its parent frame.
    for (unsigned int i = 0; i < info->try_count; ++i) {
        const auto &block = info->tries[i];
        if (frame->state < block.first || frame->state > block.last ||
            (scope && (block.first <= scope->block->last || block.last_catch > scope->block->last_catch))) {
            continue;
        }
        for (int j = 0; j < block.count; ++j) {
            const auto &handler = block.handlers[j];
            const CxxCatchableType *type = handler.type ? find_type(handler, exception->info) : nullptr;
            if (!handler.type || type) {
                enter_catch(record, frame, info, scope, exception, &block, handler, type);
            }
        }
    }
    return ExceptionContinueSearch;
}

[[noreturn]] void raise_exception(Thrown *exception)
{
    ++uncaught;
    exception->propagating = true;
    EXCEPTION_RECORD record = {};
    record.ExceptionCode = exception_code;
    record.ExceptionFlags = EXCEPTION_NONCONTINUABLE;
    record.NumberParameters = 4;
    record.ExceptionInformation[0] = metadata_version;
    record.ExceptionInformation[1] = static_cast<ULONG_PTR>(reinterpret_cast<uintptr_t>(exception->object));
    record.ExceptionInformation[2] = static_cast<ULONG_PTR>(reinterpret_cast<uintptr_t>(exception->info));
    // The first three arguments are the x86 C++ ABI. The fourth is XBDK's
    // bookkeeping and lets nested SEH dispatches identify their own exception.
    record.ExceptionInformation[3] = static_cast<ULONG_PTR>(reinterpret_cast<uintptr_t>(exception));
    RtlRaiseException(&record);
    __std_terminate();
}

} // namespace

extern "C" int __cdecl xbdkCxxFrameHandler(EXCEPTION_RECORD *record, FunctionFrame *frame, CONTEXT *, void *,
                                           const FunctionInfo *info)
{
    if ((info->version & 0x1fffffff) != metadata_version) {
        return ExceptionContinueSearch;
    }
    if (record->ExceptionFlags & exception_unwind) {
        unwind_to(frame, info, -1);
        return ExceptionContinueSearch;
    }
    return dispatch(record, frame, info, nullptr);
}

extern "C" [[noreturn]] void __stdcall _CxxThrowException(void *object, const CxxThrowInfo *info)
{
    if (!info) {
        if (!active_catch) {
            __std_terminate();
        }
        raise_exception(active_catch->exception);
    }
    Thrown exception = {info, object, nullptr, 0, false};
    raise_exception(&exception);
}

extern "C" int __cdecl _xbdk_cxx_exception_filter(const EXCEPTION_RECORD *record)
{
    if (get_exception(record)) {
        __std_terminate();
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

void cxx_copy_exception(CxxStoredException *stored, const void *object)
{
    copy_object(stored->object, object, stored->info->types->types[0]);
}

CxxExceptionSource cxx_current_exception()
{
    if (!active_catch) {
        return {};
    }
    const auto *exception = active_catch->exception;
    return {exception->info, exception->object, exception->stored};
}

void cxx_retain_exception(CxxStoredException *stored)
{
    if (stored && !stored->permanent) {
        __atomic_add_fetch(&stored->references, 1, __ATOMIC_RELAXED);
    }
}

void cxx_release_exception(CxxStoredException *stored)
{
    if (stored && !stored->permanent && __atomic_sub_fetch(&stored->references, 1, __ATOMIC_ACQ_REL) == 0) {
        destroy_object(stored->object, stored->info);
        free(stored);
    }
}

[[noreturn]] void cxx_rethrow_exception(CxxStoredException *stored)
{
    if (!stored) {
        __std_terminate();
    }
    cxx_retain_exception(stored);
    Thrown exception = {stored->info, stored->object, stored, 0, false};
    raise_exception(&exception);
}

int cxx_uncaught_exceptions()
{
    return uncaught;
}
