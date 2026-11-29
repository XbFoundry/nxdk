#include <array>
#include <cstdlib>
#include <cstring>

#include <gtest/gtest.h>
#include <png.h>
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

TEST(ZlibPackage, DecodesPngWithSdkLibpng)
{
    // One RGBA pixel, generated from the PNG IHDR, IDAT and IEND chunks.
    constexpr unsigned char png[] =
        "\x89\x50\x4e\x47\x0d\x0a\x1a\x0a\x00\x00\x00\x0d"
        "\x49\x48\x44\x52\x00\x00\x00\x01\x00\x00\x00\x01"
        "\x08\x06\x00\x00\x00\x1f\x15\xc4\x89\x00\x00\x00"
        "\x0d\x49\x44\x41\x54\x78\x9c\x63\x10\x32\x09\xfb"
        "\x0f\x00\x02\x94\x01\x9c\x1d\x5b\x46\x5f\x00\x00"
        "\x00\x00\x49\x45\x4e\x44\xae\x42\x60\x82";

    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    ASSERT_NE(png_image_begin_read_from_memory(&image, png, sizeof(png) - 1), 0) << image.message;
    image.format = PNG_FORMAT_RGBA;
    std::array<unsigned char, 4> pixel{};
    const auto decoded = png_image_finish_read(&image, nullptr, pixel.data(), 0, nullptr);
    png_image_free(&image);

    ASSERT_NE(decoded, 0) << image.message;
    const std::array<unsigned char, 4> expected{0x12, 0x34, 0x56, 0xff};
    EXPECT_EQ(pixel, expected);
}
