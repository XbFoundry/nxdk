// Build the SDK's implementation into the guest so the test can inspect the private list.
#include <winapi/fiber.c>

uintptr_t openssl_test_fls_first_thread(void)
{
    EnterCriticalSection(&fls_lock);
    const PLIST_ENTRY entry = fls_nodes_list.Flink;
    const uintptr_t address = entry == &fls_nodes_list ? 0 : (uintptr_t)entry;
    LeaveCriticalSection(&fls_lock);
    return address;
}
