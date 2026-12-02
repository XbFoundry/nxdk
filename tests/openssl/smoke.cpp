#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <memory>

#include <threads.h>

#include <bcrypt.h>
#include <gtest/gtest.h>
#include <nxdk/entropy.h>
#include <windows.h>
#include <xboxkrnl/ntstatus.h>
#include <xboxkrnl/xboxkrnl.h>
#include <openssl/core_names.h>
#include <openssl/crypto.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/params.h>
#include <openssl/rand.h>
#include <openssl/ssl.h>

extern "C" std::uintptr_t openssl_test_fls_first_thread();

namespace {

struct ThreadCleanupState {
    CRYPTO_THREAD_LOCAL key;
    std::atomic<int> calls{0};
};

int set_openssl_thread_local(void *argument)
{
    auto *state = static_cast<ThreadCleanupState *>(argument);
    return CRYPTO_THREAD_set_local(&state->key, state) ? 0 : 1;
}

DWORD __stdcall set_openssl_win32_thread_local(void *argument)
{
    return set_openssl_thread_local(argument);
}

struct TlsReuseState {
    DWORD old_index;
    CRYPTO_THREAD_LOCAL key;
    std::atomic<int> cleanup_calls{0};
};

DWORD __stdcall reuse_tls_index(void *argument)
{
    auto *state = static_cast<TlsReuseState *>(argument);
    if (!TlsSetValue(state->old_index, &state->cleanup_calls) || !TlsFree(state->old_index)) {
        return 1;
    }

    const int initialized = CRYPTO_THREAD_init_local(&state->key, [](void *value) {
        ++*static_cast<std::atomic<int> *>(value);
    });
    return initialized ? 0 : 1;
}

void __stdcall allocate_during_fls_cleanup(void *argument)
{
    auto *index = static_cast<DWORD *>(argument);
    *index = FlsAlloc(nullptr);
    if (*index != FLS_OUT_OF_INDEXES) {
        FlsSetValue(*index, argument);
    }
}

struct CrtFlsProbe {
    HANDLE thread = nullptr;
    std::uintptr_t head_entry = 0;
};

CrtFlsProbe crt_fls_probe;

void __cdecl capture_crt_fls_list()
{
    if (NT_SUCCESS(ObOpenObjectByPointer(KeGetCurrentThread(), &PsThreadObjectType, &crt_fls_probe.thread))) {
        crt_fls_probe.head_entry = openssl_test_fls_first_thread();
    }
}

} // namespace

// Capture the list on the bootstrap thread after the SDK initializes it.
#pragma comment(linker, "/include:_openssl_crt_fls_probe")
extern "C" {
__attribute__((section(".CRT$XXU"))) void(__cdecl *openssl_crt_fls_probe)(void) = capture_crt_fls_list;
}

TEST(OpenSSLPackage, DoesNotRetainFlsForTerminatedCrtThread)
{
    const std::unique_ptr<void, decltype(&CloseHandle)> startup_thread(crt_fls_probe.thread, CloseHandle);
    ASSERT_NE(startup_thread, nullptr);
    ASSERT_EQ(WaitForSingleObject(startup_thread.get(), 5000), WAIT_OBJECT_0);

    const auto main_entry = openssl_test_fls_first_thread();
    ASSERT_NE(main_entry, 0u);
    EXPECT_NE(main_entry, crt_fls_probe.head_entry);
}

TEST(OpenSSLPackage, CleansUpThreadLocalStorageOnThreadExit)
{
    ThreadCleanupState state{};
    ASSERT_EQ(CRYPTO_THREAD_init_local(&state.key, [](void *value) {
                  auto *thread = static_cast<ThreadCleanupState *>(value);
                  // Leave a value at the limit so a duplicate cleanup pass is observable.
                  if (++thread->calls <= TSS_DTOR_ITERATIONS) {
                      CRYPTO_THREAD_set_local(&thread->key, value);
                  }
              }),
              1);
    const std::unique_ptr<CRYPTO_THREAD_LOCAL, decltype(&CRYPTO_THREAD_cleanup_local)> key(
        &state.key, CRYPTO_THREAD_cleanup_local);

    const std::unique_ptr<void, decltype(&CloseHandle)> win32_thread(
        CreateThread(nullptr, 0, set_openssl_win32_thread_local, &state, 0, nullptr), CloseHandle);
    ASSERT_NE(win32_thread, nullptr);
    ASSERT_EQ(WaitForSingleObject(win32_thread.get(), INFINITE), WAIT_OBJECT_0);
    DWORD exit_code;
    ASSERT_TRUE(GetExitCodeThread(win32_thread.get(), &exit_code));
    ASSERT_EQ(exit_code, 0u);
    EXPECT_EQ(state.calls.load(), TSS_DTOR_ITERATIONS) << "Win32 worker";

    const thrd_start_t c11_starts[] = {
        set_openssl_thread_local,
        [](void *argument) {
            thrd_exit(set_openssl_thread_local(argument));
            return 1;
        },
    };
    for (const auto start : c11_starts) {
        SCOPED_TRACE(start == set_openssl_thread_local ? "C11 return" : "C11 thrd_exit");
        state.calls = 0;
        thrd_t worker;
        ASSERT_EQ(thrd_create(&worker, start, &state), thrd_success);
        int result;
        ASSERT_EQ(thrd_join(worker, &result), thrd_success);
        ASSERT_EQ(result, 0);
        EXPECT_EQ(state.calls.load(), TSS_DTOR_ITERATIONS);
    }
}

TEST(OpenSSLPackage, ReusedTlsIndexStartsEmptyOnMainAndWorker)
{
    TlsReuseState state{};
    state.old_index = TlsAlloc();
    ASSERT_NE(state.old_index, TLS_OUT_OF_INDEXES);
    ASSERT_TRUE(TlsSetValue(state.old_index, &state.cleanup_calls));

    const std::unique_ptr<void, decltype(&CloseHandle)> worker(
        CreateThread(nullptr, 0, reuse_tls_index, &state, 0, nullptr), CloseHandle);
    ASSERT_NE(worker, nullptr);
    ASSERT_EQ(WaitForSingleObject(worker.get(), INFINITE), WAIT_OBJECT_0);
    DWORD exit_code;
    ASSERT_TRUE(GetExitCodeThread(worker.get(), &exit_code));
    ASSERT_EQ(exit_code, 0u);
    const std::unique_ptr<CRYPTO_THREAD_LOCAL, decltype(&CRYPTO_THREAD_cleanup_local)> key(
        &state.key, CRYPTO_THREAD_cleanup_local);

    ASSERT_EQ(state.key, state.old_index);
    EXPECT_EQ(CRYPTO_THREAD_get_local(&state.key), nullptr);
    EXPECT_EQ(state.cleanup_calls.load(), 0);
}

TEST(OpenSSLPackage, KeepsFlsIndexReservedWhileRunningDestructor)
{
    const DWORD original_index = FlsAlloc(allocate_during_fls_cleanup);
    ASSERT_NE(original_index, FLS_OUT_OF_INDEXES);

    DWORD callback_index = FLS_OUT_OF_INDEXES;
    ASSERT_TRUE(FlsSetValue(original_index, &callback_index));
    ASSERT_TRUE(FlsFree(original_index));
    ASSERT_NE(callback_index, FLS_OUT_OF_INDEXES);
    EXPECT_NE(callback_index, original_index);
    EXPECT_EQ(FlsGetValue(callback_index), &callback_index);
    EXPECT_TRUE(FlsFree(callback_index));
}

TEST(OpenSSLPackage, UsesSdkWin32Atomics)
{
    constexpr LONG64 high_bit = 1LL << 40;
    alignas(8) volatile LONG64 wide = high_bit | 1;
    EXPECT_EQ(InterlockedAdd64(&wide, 2), high_bit | 3);
    EXPECT_EQ(InterlockedAnd64(&wide, high_bit | 2), high_bit | 3);
    EXPECT_EQ(InterlockedOr64(&wide, 1), high_bit | 2);
    EXPECT_EQ(InterlockedOr64(&wide, 0), high_bit | 3);

    volatile LONG value = 1;
    EXPECT_EQ(InterlockedOr(&value, 2), 1);
    EXPECT_EQ(InterlockedOr(&value, 0), 3);
}

TEST(OpenSSLPackage, UsesSdkAnsiSemaphore)
{
    HANDLE semaphore = CreateSemaphoreA(nullptr, 0, 1, nullptr);
    ASSERT_NE(semaphore, nullptr);
    EXPECT_EQ(WaitForSingleObject(semaphore, 0), WAIT_TIMEOUT);
    EXPECT_TRUE(ReleaseSemaphore(semaphore, 1, nullptr));
    EXPECT_EQ(WaitForSingleObject(semaphore, 0), WAIT_OBJECT_0);
    EXPECT_TRUE(CloseHandle(semaphore));
}

TEST(OpenSSLPackage, ComputesSHA256)
{
    constexpr std::array<unsigned char, 32> expected{
        0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea, 0x41, 0x41, 0x40,
        0xde, 0x5d, 0xae, 0x22, 0x23, 0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17,
        0x7a, 0x9c, 0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad};
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int digest_size = 0;

    ASSERT_EQ(
        EVP_Digest("abc", 3, digest.data(), &digest_size, EVP_sha256(), nullptr),
        1);
    ASSERT_EQ(digest_size, expected.size());
    EXPECT_TRUE(std::equal(expected.begin(), expected.end(), digest.begin()));
}

TEST(OpenSSLPackage, CreatesTLSContext)
{
    std::unique_ptr<OSSL_LIB_CTX, decltype(&OSSL_LIB_CTX_free)> library(
        OSSL_LIB_CTX_new(), OSSL_LIB_CTX_free);
    ASSERT_NE(library, nullptr);
    std::unique_ptr<EVP_RAND, decltype(&EVP_RAND_free)> algorithm(
        EVP_RAND_fetch(library.get(), "TEST-RAND", nullptr), EVP_RAND_free);
    ASSERT_NE(algorithm, nullptr);
    std::unique_ptr<EVP_RAND_CTX, decltype(&EVP_RAND_CTX_free)> random(
        EVP_RAND_CTX_new(algorithm.get(), nullptr), EVP_RAND_CTX_free);
    ASSERT_NE(random, nullptr);

    // Supply deterministic bytes only to this test's private library context.
    std::array<unsigned char, 256> test_entropy{};
    unsigned int strength = 256;
    const OSSL_PARAM params[] = {
        OSSL_PARAM_construct_uint(OSSL_RAND_PARAM_STRENGTH, &strength),
        OSSL_PARAM_construct_octet_string(OSSL_RAND_PARAM_TEST_ENTROPY,
                                          test_entropy.data(),
                                          test_entropy.size()),
        OSSL_PARAM_construct_end(),
    };
    ASSERT_EQ(EVP_RAND_instantiate(random.get(), strength, 0, nullptr, 0, params),
              1);
    ASSERT_EQ(RAND_set0_private(library.get(), random.get()), 1);
    random.release();

    std::unique_ptr<SSL_CTX, decltype(&SSL_CTX_free)> context(
        SSL_CTX_new_ex(library.get(), nullptr, TLS_method()), SSL_CTX_free);
    ASSERT_NE(context, nullptr)
        << ERR_error_string(ERR_peek_last_error(), nullptr);
    EXPECT_EQ(SSL_CTX_set_min_proto_version(context.get(), TLS1_2_VERSION), 1);
    EXPECT_EQ(SSL_CTX_get_min_proto_version(context.get()), TLS1_2_VERSION);
}

TEST(OpenSSLPackage, SeedsFromTheRegisteredSdkSource)
{
    std::array<unsigned char, NXDK_GETENTROPY_MAX + 1> bytes{};
    EXPECT_EQ(getentropy(nullptr, 0), 0);
    EXPECT_EQ(getentropy(nullptr, 1), -1);
    EXPECT_EQ(errno, EFAULT);
    EXPECT_EQ(getentropy(bytes.data(), bytes.size()), -1);
    EXPECT_EQ(errno, EIO);
    EXPECT_EQ(getentropy(bytes.data(), 1), -1);
    EXPECT_EQ(errno, ENOSYS);

    using Context = std::unique_ptr<OSSL_LIB_CTX, decltype(&OSSL_LIB_CTX_free)>;
    const Context unseeded(OSSL_LIB_CTX_new(), OSSL_LIB_CTX_free);
    ASSERT_NE(unseeded, nullptr);
    EXPECT_EQ(RAND_bytes_ex(unseeded.get(), bytes.data(), 32, 0), 0);
    ERR_clear_error();

    // BCrypt and OpenSSL share the same process-wide entropy source.
    std::array<UCHAR, 2 * NXDK_GETENTROPY_MAX + 1> output;
    const decltype(output) cleared{};
    const ULONG flags = BCRYPT_USE_SYSTEM_PREFERRED_RNG;
    output.fill(0xA5);
    EXPECT_EQ(BCryptGenRandom(nullptr, output.data(), output.size(), flags),
              static_cast<NTSTATUS>(STATUS_UNSUCCESSFUL));
    EXPECT_EQ(output, cleared);

    // This fixture drives the SDK adapter with test data. Applications must
    // register a cryptographically secure source.
    static bool fail = true;
    static unsigned int calls = 0;
    static unsigned int fail_on_call = 0;
    const auto source = +[](void *buffer, size_t length) {
        ++calls;
        std::memset(buffer, 0x42, length);
        return fail || calls == fail_on_call ? -1 : 0;
    };
    EXPECT_EQ(nxSetEntropySource(nullptr), -1);
    EXPECT_EQ(errno, EINVAL);
    ASSERT_EQ(nxSetEntropySource(source), 0);
    EXPECT_EQ(nxSetEntropySource(source), 0);
    EXPECT_EQ(nxSetEntropySource(+[](void *, size_t) { return -1; }), -1);
    EXPECT_EQ(errno, EBUSY);
    EXPECT_EQ(getentropy(bytes.data(), 1), -1);
    EXPECT_EQ(errno, EIO);
    EXPECT_EQ(bytes[0], 0);
    EXPECT_EQ(RAND_bytes_ex(unseeded.get(), bytes.data(), 32, 0), 0);
    ERR_clear_error();

    fail = false;
    EXPECT_EQ(getentropy(bytes.data(), NXDK_GETENTROPY_MAX), 0);
    EXPECT_EQ(bytes[NXDK_GETENTROPY_MAX - 1], 0x42);
    const Context seeded(OSSL_LIB_CTX_new(), OSSL_LIB_CTX_free);
    ASSERT_NE(seeded, nullptr);
    EXPECT_EQ(RAND_bytes_ex(seeded.get(), bytes.data(), 32, 0), 1)
        << ERR_error_string(ERR_peek_last_error(), nullptr);

    calls = 0;
    output.fill(0xA5);
    ASSERT_EQ(BCryptGenRandom(nullptr, output.data(), output.size(), flags),
              static_cast<NTSTATUS>(STATUS_SUCCESS));
    EXPECT_EQ(calls, 3u);
    EXPECT_TRUE(std::all_of(output.begin(), output.end(),
                            [](UCHAR byte) { return byte == 0x42; }));

    calls = 0;
    fail_on_call = 2;
    output.fill(0xA5);
    EXPECT_EQ(BCryptGenRandom(nullptr, output.data(), output.size(), flags),
              static_cast<NTSTATUS>(STATUS_UNSUCCESSFUL));
    EXPECT_EQ(calls, 2u);
    EXPECT_EQ(output, cleared);
    fail_on_call = 0;
}
