#include <array>
#include <cstdlib>
#include <cstring>

#include <gtest/gtest.h>
#include <zlib.h>

namespace {

voidpf allocate(voidpf, uInt count, uInt size)
{
    return std::calloc(count, size);
}

void release(voidpf, voidpf allocation) { std::free(allocation); }

} // namespace

TEST(ZlibPackage, RoundTripsCompressedData)
{
    Bytef input[] = "XBDK package test: a repeated repeated message";
    std::array<Bytef, 128> compressed{};
    std::array<Bytef, sizeof(input)> restored{};

    EXPECT_STREQ(zlibVersion(), ZLIB_VERSION);
    // A Z_SOLO build expects the caller to provide allocation hooks.
    z_stream encoder{};
    encoder.zalloc = allocate;
    encoder.zfree = release;
    ASSERT_EQ(deflateInit(&encoder, Z_DEFAULT_COMPRESSION), Z_OK);
    encoder.next_in = input;
    encoder.avail_in = sizeof(input);
    encoder.next_out = compressed.data();
    encoder.avail_out = compressed.size();
    const int encode_status = deflate(&encoder, Z_FINISH);
    const uInt compressed_size = encoder.total_out;
    EXPECT_EQ(deflateEnd(&encoder), Z_OK);
    ASSERT_EQ(encode_status, Z_STREAM_END);

    z_stream decoder{};
    decoder.zalloc = allocate;
    decoder.zfree = release;
    ASSERT_EQ(inflateInit(&decoder), Z_OK);
    decoder.next_in = compressed.data();
    decoder.avail_in = compressed_size;
    decoder.next_out = restored.data();
    decoder.avail_out = restored.size();
    const int decode_status = inflate(&decoder, Z_FINISH);
    const uLong restored_size = decoder.total_out;
    EXPECT_EQ(inflateEnd(&decoder), Z_OK);
    ASSERT_EQ(decode_status, Z_STREAM_END);
    ASSERT_EQ(restored_size, sizeof(input));
    EXPECT_EQ(std::memcmp(restored.data(), input, sizeof(input)), 0);
}
