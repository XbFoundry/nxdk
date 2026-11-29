#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <memory>

#include <gtest/gtest.h>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avio.h>
#include <libavutil/mem.h>
}

#include "fixtures.hpp"

namespace {

struct MemoryInput {
    const std::uint8_t *data;
    int remaining;
};

int read_memory(void *opaque, std::uint8_t *buffer, int size)
{
    auto &input = *static_cast<MemoryInput *>(opaque);
    if (input.remaining == 0) {
        return AVERROR_EOF;
    }
    const int count = std::min(size, input.remaining);
    std::memcpy(buffer, input.data, count);
    input.data += count;
    input.remaining -= count;
    return count;
}

void free_io(AVIOContext *io)
{
    av_freep(&io->buffer);
    avio_context_free(&io);
}

void free_decoder(AVCodecContext *decoder) { avcodec_free_context(&decoder); }

void free_frame(AVFrame *frame) { av_frame_free(&frame); }

void free_packet(AVPacket *packet) { av_packet_free(&packet); }

void decode_frame(AVCodecContext *decoder, const AVPacket *packet)
{
    std::unique_ptr<AVFrame, decltype(&free_frame)> frame(av_frame_alloc(),
                                                          free_frame);
    ASSERT_NE(frame, nullptr);
    ASSERT_EQ(avcodec_send_packet(decoder, packet), 0);
    int status = avcodec_receive_frame(decoder, frame.get());
    if (status == AVERROR(EAGAIN)) {
        ASSERT_EQ(avcodec_send_packet(decoder, nullptr), 0);
        status = avcodec_receive_frame(decoder, frame.get());
    }
    ASSERT_EQ(status, 0);
    ASSERT_EQ(frame->width, 64);
    ASSERT_EQ(frame->height, 48);
    ASSERT_EQ(frame->format, AV_PIX_FMT_YUV420P);
    ASSERT_NE(frame->data[0], nullptr);

    const auto *luma = frame->data[0] + 24 * frame->linesize[0];
    EXPECT_NEAR(luma[8], 235, 5);
    EXPECT_NEAR(luma[56], 16, 5);
}

void decode_from_memory(MemoryInput source, AVCodecID codec_id)
{
    constexpr int buffer_size = 4096;
    std::unique_ptr<std::uint8_t, decltype(&av_free)> buffer(
        static_cast<std::uint8_t *>(av_malloc(buffer_size)), av_free);
    ASSERT_NE(buffer, nullptr);
    std::unique_ptr<AVIOContext, decltype(&free_io)> io(
        avio_alloc_context(buffer.get(), buffer_size, 0, &source, read_memory,
                           nullptr, nullptr),
        free_io);
    ASSERT_NE(io, nullptr);
    buffer.release();

    const AVCodec *codec = avcodec_find_decoder(codec_id);
    ASSERT_NE(codec, nullptr);

    std::unique_ptr<AVCodecContext, decltype(&free_decoder)> decoder(
        avcodec_alloc_context3(codec), free_decoder);
    ASSERT_NE(decoder, nullptr);
    decoder->thread_count = 1;
    ASSERT_EQ(avcodec_open2(decoder.get(), codec, nullptr), 0);
    std::unique_ptr<AVPacket, decltype(&free_packet)> packet(av_packet_alloc(),
                                                             free_packet);
    ASSERT_NE(packet, nullptr);
    const int packet_size = source.remaining;
    ASSERT_EQ(av_new_packet(packet.get(), packet_size), 0);
    ASSERT_EQ(avio_read(io.get(), packet->data, packet_size), packet_size);
    decode_frame(decoder.get(), packet.get());
}

TEST(FFmpegPackage, DecodesH264FromMemory)
{
    decode_from_memory({h264_frame, sizeof(h264_frame)}, AV_CODEC_ID_H264);
}

TEST(FFmpegPackage, DecodesMPEG2FromMemory)
{
    decode_from_memory({mpeg2_frame, sizeof(mpeg2_frame)},
                       AV_CODEC_ID_MPEG2VIDEO);
}

TEST(FFmpegPackage, DecodesH263PlusFromMemory)
{
    decode_from_memory({h263p_frame, sizeof(h263p_frame)}, AV_CODEC_ID_H263P);
}

TEST(FFmpegPackage, UsesSdkExponentialAndRoundingFunctions)
{
    EXPECT_DOUBLE_EQ(::exp2(10.0), 1024.0);
    EXPECT_DOUBLE_EQ(::exp2(0.5), 1.4142135623730951);
    EXPECT_FLOAT_EQ(::exp2f(-3.0f), 0.125f);
    EXPECT_EQ(::lrint(2.5), 2L);
    EXPECT_EQ(::lrintf(-2.75f), -3L);
    EXPECT_EQ(::llrint(-3.5), -4LL);
}

TEST(FFmpegPackage, UsesSdkAlignedReallocation)
{
    constexpr std::size_t alignment = 64;
    constexpr std::uint8_t pattern = 0x5a;
    std::unique_ptr<std::uint8_t, decltype(&_aligned_free)> block(
        static_cast<std::uint8_t *>(_aligned_malloc(19, alignment)), _aligned_free);
    ASSERT_NE(block, nullptr);
    std::memset(block.get(), pattern, 19);

    errno = 0;
    EXPECT_EQ(_aligned_realloc(block.get(), 128, 3), nullptr);
    EXPECT_EQ(errno, EINVAL);
    auto *grown = static_cast<std::uint8_t *>(_aligned_realloc(block.get(), 137, alignment));
    ASSERT_NE(grown, nullptr);
    block.release();
    block.reset(grown);

    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(block.get()) % alignment, 0u);
    EXPECT_TRUE(std::all_of(grown, grown + 19, [](std::uint8_t value) { return value == pattern; }));
    EXPECT_EQ(_aligned_realloc(block.release(), 0, alignment), nullptr);
}

} // namespace
