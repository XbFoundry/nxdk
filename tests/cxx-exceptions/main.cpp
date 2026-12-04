// SPDX-License-Identifier: MIT

#include <exception>
#include <stdexcept>
#include <thread>
#include <vector>
#include <windows.h>

void throw_across_frame(int &unwound);
extern "C" int check_c_seh();

static bool cross_frame_unwind()
{
    int unwound = -1;
    try {
        throw_across_frame(unwound);
    } catch (int value) {
        return value == 42 && unwound == 1 && std::uncaught_exceptions() == 0;
    }
    return false;
}

static bool nested_rethrow()
{
    int inside = 0;
    try {
        try {
            throw 17;
        } catch (int original) {
            try {
                throw 25;
            } catch (int nested) {
                inside = nested;
            }
            if (original != 17) {
                return false;
            }
            throw;
        }
    } catch (int value) {
        return value == 17 && inside == 25;
    }
    return false;
}

struct BaseError {
    int value;
};

struct OtherBase {
    int padding;
};

struct DerivedError : OtherBase, BaseError {
    int &alive;

    explicit DerivedError(int &count) : OtherBase{0}, BaseError{42}, alive(count) { ++alive; }
    DerivedError(const DerivedError &other) : OtherBase(other), BaseError(other), alive(other.alive) { ++alive; }
    ~DerivedError() { --alive; }
};

static bool typed_base_and_lifetime()
{
    int alive = 0;
    bool matched = false;
    try {
        throw DerivedError(alive);
    } catch (const BaseError &error) {
        matched = error.value == 42 && alive == 1;
    }
    return matched && alive == 0;
}

static bool pointer_to_base()
{
    int alive = 0;
    DerivedError error(alive);
    const auto *expected = static_cast<BaseError *>(&error);
    try {
        throw &error;
    } catch (BaseError *caught) {
        return caught == expected;
    }
    return false;
}

static bool exception_pointer()
{
    int alive = 0;
    std::exception_ptr pointer;
    try {
        throw DerivedError(alive);
    } catch (...) {
        pointer = std::current_exception();
    }
    if (!pointer || alive != 1 || std::current_exception()) {
        return false;
    }
    auto copied = pointer;
    pointer = nullptr;
    bool matched = false;
    try {
        std::rethrow_exception(copied);
    } catch (const DerivedError &error) {
        matched = error.value == 42;
    }
    copied = nullptr;
    return matched && alive == 0;
}

static bool make_exception_pointer()
{
    const auto pointer = std::make_exception_ptr(42);
    try {
        std::rethrow_exception(pointer);
    } catch (int value) {
        return value == 42;
    }
    return false;
}

static bool capture_copy_failure()
{
    struct Error {
        Error() = default;
        Error(const Error &) { throw 42; }
    };
    std::exception_ptr pointer;
    try {
        throw Error{};
    } catch (...) {
        pointer = std::current_exception();
    }
    try {
        std::rethrow_exception(pointer);
    } catch (int value) {
        return value == 42;
    }
    return false;
}

static bool nested_throw_unwinds_catch()
{
    int alive = 0;
    try {
        try {
            throw DerivedError(alive);
        } catch (...) {
            throw 42;
        }
    } catch (int value) {
        return value == 42 && alive == 0 && std::uncaught_exceptions() == 0;
    }
    return false;
}

static bool libcxx_throws()
{
    try {
        std::vector<int> values;
        return values.at(1) == 42;
    } catch (const std::out_of_range &) {
        return true;
    }
}

static bool catches_are_thread_local()
{
    bool thread_result = false;
    try {
        throw 42;
    } catch (...) {
        std::thread worker([&] {
            thread_result = !std::current_exception() && std::uncaught_exceptions() == 0 && cross_frame_unwind();
        });
        worker.join();
        return thread_result && std::current_exception();
    }
}

static DWORD WINAPI unhandled_throw(void *)
{
    throw 42;
}

static bool unhandled_terminates()
{
    const auto previous = std::set_terminate([] { ExitThread(42); });
    HANDLE thread = CreateThread(nullptr, 0, unhandled_throw, nullptr, 0, nullptr);
    DWORD result = 0;
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        GetExitCodeThread(thread, &result);
        CloseHandle(thread);
    }
    std::set_terminate(previous);
    return result == 42;
}

int main()
{
    const struct {
        const char *name;
        bool (*run)();
    } tests[] = {
        {"cross_frame_unwind", cross_frame_unwind},
        {"nested_rethrow", nested_rethrow},
        {"typed_base_and_lifetime", typed_base_and_lifetime},
        {"pointer_to_base", pointer_to_base},
        {"nested_throw_unwinds_catch", nested_throw_unwinds_catch},
        {"exception_pointer", exception_pointer},
        {"make_exception_pointer", make_exception_pointer},
        {"capture_copy_failure", capture_copy_failure},
        {"libcxx_throws", libcxx_throws},
        {"catches_are_thread_local", catches_are_thread_local},
        {"unhandled_terminates", unhandled_terminates},
        {"c_seh", [] { return check_c_seh() != 0; }},
    };
    int failed = 0;
    for (const auto &test : tests) {
        DbgPrint("CXX_EH_RUN %s\n", test.name);
        const bool passed = test.run();
        failed += !passed;
        DbgPrint("NXDK_CASE %s CxxExceptions %s 0\n", passed ? "PASS" : "FAIL", test.name);
    }
    DbgPrint("NXDK_RESULT %d %u\n", failed != 0, static_cast<unsigned int>(sizeof(tests) / sizeof(tests[0])));
    Sleep(1000);
    return failed != 0;
}
