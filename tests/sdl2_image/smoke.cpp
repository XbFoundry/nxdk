#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>

#include <SDL_image.h>
#include <gtest/gtest.h>
#include <jpeglib.h>

namespace {

void CheckPixel(SDL_Surface *image, std::array<Uint8, 4> expected)
{
    ASSERT_NE(image, nullptr) << IMG_GetError();
    ASSERT_EQ(image->w, 1);
    ASSERT_EQ(image->h, 1);
    auto *pixel = SDL_ConvertSurfaceFormat(image, SDL_PIXELFORMAT_RGBA32, 0);
    ASSERT_NE(pixel, nullptr) << SDL_GetError();
    std::array<Uint8, 4> actual{};
    SDL_GetRGBA(*static_cast<const Uint32 *>(pixel->pixels), pixel->format,
                &actual[0], &actual[1], &actual[2], &actual[3]);
    SDL_FreeSurface(pixel);
    EXPECT_EQ(actual, expected);
}

} // namespace

TEST(SDL2ImagePackage, DecodesPng)
{
    // One RGBA pixel encoded with PNG IHDR, IDAT, and IEND chunks.
    constexpr unsigned char png[] =
        "\x89\x50\x4e\x47\x0d\x0a\x1a\x0a\x00\x00\x00\x0d"
        "\x49\x48\x44\x52\x00\x00\x00\x01\x00\x00\x00\x01"
        "\x08\x06\x00\x00\x00\x1f\x15\xc4\x89\x00\x00\x00"
        "\x0d\x49\x44\x41\x54\x78\x9c\x63\x10\x32\x09\xfb"
        "\x0f\x00\x02\x94\x01\x9c\x1d\x5b\x46\x5f\x00\x00"
        "\x00\x00\x49\x45\x4e\x44\xae\x42\x60\x82";
    auto *stream = SDL_RWFromConstMem(png, sizeof(png) - 1);
    ASSERT_NE(stream, nullptr);
    std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> image(IMG_Load_RW(stream, 1), SDL_FreeSurface);

    CheckPixel(image.get(), {0x12, 0x34, 0x56, 0xff});
}

TEST(SDL2ImagePackage, DecodesJpeg)
{
    jpeg_error_mgr errors{};
    jpeg_compress_struct compressor{};
    compressor.err = jpeg_std_error(&errors);
    jpeg_create_compress(&compressor);

    unsigned char *data = nullptr;
    unsigned long size = 0;
    jpeg_mem_dest(&compressor, &data, &size);
    compressor.image_width = 1;
    compressor.image_height = 1;
    compressor.input_components = 1;
    compressor.in_color_space = JCS_GRAYSCALE;
    jpeg_set_defaults(&compressor);
    jpeg_start_compress(&compressor, TRUE);
    JSAMPLE gray = 0x80;
    JSAMPROW row = &gray;
    jpeg_write_scanlines(&compressor, &row, 1);
    jpeg_finish_compress(&compressor);
    jpeg_destroy_compress(&compressor);

    std::unique_ptr<unsigned char, decltype(&std::free)> buffer(data, std::free);
    ASSERT_GT(size, 0u);
    auto *stream = SDL_RWFromConstMem(buffer.get(), static_cast<int>(size));
    ASSERT_NE(stream, nullptr);
    std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> image(IMG_Load_RW(stream, 1), SDL_FreeSurface);

    CheckPixel(image.get(), {gray, gray, gray, 0xff});
}
