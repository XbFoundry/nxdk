// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <bcrypt.h>
#include <xboxkrnl/ntstatus.h>

TEST(BCrypt, ValidatesSystemPreferredArguments)
{
    UCHAR byte = 0xA5;
    const ULONG preferred = BCRYPT_USE_SYSTEM_PREFERRED_RNG;

    EXPECT_EQ(BCryptGenRandom(nullptr, &byte, 1, 0), static_cast<NTSTATUS>(STATUS_INVALID_HANDLE));
    EXPECT_EQ(BCryptGenRandom(&byte, &byte, 1, preferred), static_cast<NTSTATUS>(STATUS_INVALID_PARAMETER));
    EXPECT_EQ(BCryptGenRandom(nullptr, nullptr, 0, preferred), static_cast<NTSTATUS>(STATUS_INVALID_PARAMETER));
    EXPECT_EQ(BCryptGenRandom(nullptr, &byte, 1, preferred | 4), static_cast<NTSTATUS>(STATUS_INVALID_PARAMETER));
    EXPECT_EQ(byte, 0xA5);
}

TEST(BCrypt, AcceptsEmptyRequestsWithAValidBuffer)
{
    UCHAR byte = 0xA5;
    const ULONG flags = BCRYPT_USE_SYSTEM_PREFERRED_RNG | BCRYPT_RNG_USE_ENTROPY_IN_BUFFER;

    EXPECT_TRUE(BCRYPT_SUCCESS(BCryptGenRandom(nullptr, &byte, 0, BCRYPT_USE_SYSTEM_PREFERRED_RNG)));
    EXPECT_TRUE(BCRYPT_SUCCESS(BCryptGenRandom(nullptr, &byte, 0, flags)));
    EXPECT_EQ(byte, 0xA5);
}
