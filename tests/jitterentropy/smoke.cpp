#include <array>

#include <gtest/gtest.h>
#include <nxdk/entropy.h>
#include <nxdk/jitterentropy.h>

TEST(JitterEntropyPackage, HandlesEmptyAndInvalidRequests)
{
    unsigned char byte = 0xa5;
    EXPECT_EQ(nxJitterEntropy(nullptr, 0), 0);
    EXPECT_EQ(nxJitterEntropy(nullptr, 1), -1);
    EXPECT_EQ(nxJitterEntropy(&byte, NXDK_GETENTROPY_MAX + 1), -1);
    EXPECT_EQ(byte, 0xa5);
}

TEST(JitterEntropyPackage, CollectsEntropyOrFailsClosed)
{
    std::array<unsigned char, 32> first;
    std::array<unsigned char, 32> second;
    const std::array<unsigned char, 32> zeros{};
    first.fill(0xa5);
    if (nxJitterEntropy(first.data(), first.size()) != 0) {
        ASSERT_EQ(first, zeros);
        second.fill(0xa5);
        ASSERT_EQ(nxJitterEntropy(second.data(), second.size()), -1);
        ASSERT_EQ(second, zeros);
        GTEST_SKIP() << "The guest timer did not yield usable jitter";
    }

    ASSERT_EQ(nxJitterEntropy(second.data(), second.size()), 0);
    EXPECT_NE(first, second);
}
