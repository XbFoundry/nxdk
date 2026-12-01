#include <algorithm>
#include <array>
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
#include <libavutil/intreadwrite.h>
#include <libavutil/mem.h>
#include <libavutil/pixdesc.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

#include "fixtures.hpp"

namespace {

class X87RoundingGuard {
  public:
    X87RoundingGuard() { asm volatile("fnstcw %0" : "=m"(original)); }
    ~X87RoundingGuard() { asm volatile("fldcw %0" : : "m"(original)); }

    void set(std::uint16_t mode) const
    {
        const auto control = static_cast<std::uint16_t>((original & ~0x0c00u) | mode);
        asm volatile("fldcw %0" : : "m"(control));
    }

  private:
    std::uint16_t original;
};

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

void free_resampler(SwrContext *resampler) { swr_free(&resampler); }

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

TEST(FFmpegPackage, DecodesOpusAndConvertsToS16)
{
    constexpr int sample_rate = 48000;
    // The OpusHead skips the first 312 samples of the 20 ms packet.
    constexpr int samples_per_channel = 960 - 312;
    constexpr int channels = 2;

    const AVCodec *codec = avcodec_find_decoder(AV_CODEC_ID_OPUS);
    ASSERT_NE(codec, nullptr);
    std::unique_ptr<AVCodecContext, decltype(&free_decoder)> decoder(avcodec_alloc_context3(codec), free_decoder);
    ASSERT_NE(decoder, nullptr);
    decoder->extradata = static_cast<std::uint8_t *>(av_mallocz(sizeof(opus_head) + AV_INPUT_BUFFER_PADDING_SIZE));
    ASSERT_NE(decoder->extradata, nullptr);
    std::memcpy(decoder->extradata, opus_head, sizeof(opus_head));
    decoder->extradata_size = sizeof(opus_head);
    decoder->pkt_timebase = {1, sample_rate};
    ASSERT_EQ(avcodec_open2(decoder.get(), codec, nullptr), 0);

    std::unique_ptr<AVPacket, decltype(&free_packet)> packet(av_packet_alloc(), free_packet);
    ASSERT_NE(packet, nullptr);
    ASSERT_EQ(av_new_packet(packet.get(), sizeof(opus_packet)), 0);
    std::memcpy(packet->data, opus_packet, sizeof(opus_packet));
    packet->pts = 0;

    std::unique_ptr<AVFrame, decltype(&free_frame)> frame(av_frame_alloc(), free_frame);
    ASSERT_NE(frame, nullptr);
    ASSERT_EQ(avcodec_send_packet(decoder.get(), packet.get()), 0);
    ASSERT_EQ(avcodec_receive_frame(decoder.get(), frame.get()), 0);
    ASSERT_EQ(frame->sample_rate, sample_rate);
    ASSERT_EQ(frame->ch_layout.nb_channels, channels);
    ASSERT_EQ(frame->nb_samples, samples_per_channel);
    ASSERT_EQ(frame->format, AV_SAMPLE_FMT_FLTP);

    const AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;
    SwrContext *swr = nullptr;
    const int status = swr_alloc_set_opts2(&swr, &stereo, AV_SAMPLE_FMT_S16, sample_rate,
                                           &frame->ch_layout, AV_SAMPLE_FMT_FLTP, frame->sample_rate, 0, nullptr);
    std::unique_ptr<SwrContext, decltype(&free_resampler)> resampler(swr, free_resampler);
    ASSERT_EQ(status, 0);
    ASSERT_EQ(swr_init(resampler.get()), 0);

    std::array<std::int16_t, samples_per_channel * channels> samples{};
    std::uint8_t *output[] = {reinterpret_cast<std::uint8_t *>(samples.data())};
    const std::uint8_t *input[] = {frame->extended_data[0], frame->extended_data[1]};
    ASSERT_EQ(swr_convert(resampler.get(), output, samples_per_channel, input, frame->nb_samples), samples_per_channel);
    EXPECT_TRUE(std::any_of(samples.begin(), samples.end(), [](std::int16_t sample) { return sample != 0; }));
}

TEST(FFmpegPackage, ScalesYuv420pToXboxPixelFormats)
{
    constexpr int input_width = 32;
    constexpr int input_height = 16;
    constexpr int output_width = 64;
    constexpr int output_height = 32;

    std::unique_ptr<AVFrame, decltype(&free_frame)> input(av_frame_alloc(), free_frame);
    ASSERT_NE(input, nullptr);
    input->format = AV_PIX_FMT_YUV420P;
    input->width = input_width;
    input->height = input_height;
    ASSERT_EQ(av_frame_get_buffer(input.get(), 32), 0);

    for (int y = 0; y < input_height; ++y) {
        auto *row = input->data[0] + y * input->linesize[0];
        std::fill_n(row, input_width / 2, 16);
        std::fill_n(row + input_width / 2, input_width / 2, 235);
    }
    for (int y = 0; y < input_height / 2; ++y) {
        std::fill_n(input->data[1] + y * input->linesize[1], input_width / 2, 128);
        std::fill_n(input->data[2] + y * input->linesize[2], input_width / 2, 128);
    }

    for (const auto format : {AV_PIX_FMT_BGR0, AV_PIX_FMT_RGB565LE, AV_PIX_FMT_RGB555LE}) {
        SCOPED_TRACE(av_get_pix_fmt_name(format));
        std::unique_ptr<SwsContext, decltype(&sws_freeContext)> scaler(
            sws_getContext(input_width, input_height, AV_PIX_FMT_YUV420P, output_width, output_height,
                           format, SWS_FAST_BILINEAR, nullptr, nullptr, nullptr),
            sws_freeContext);
        ASSERT_NE(scaler, nullptr);

        std::unique_ptr<AVFrame, decltype(&free_frame)> output(av_frame_alloc(), free_frame);
        ASSERT_NE(output, nullptr);
        output->format = format;
        output->width = output_width;
        output->height = output_height;
        ASSERT_EQ(av_frame_get_buffer(output.get(), 32), 0);
        ASSERT_EQ(sws_scale(scaler.get(), input->data, input->linesize, 0, input_height,
                            output->data, output->linesize),
                  output_height);

        const auto *row = output->data[0] + output_height / 2 * output->linesize[0];
        constexpr int black_x = output_width / 4;
        constexpr int white_x = output_width * 3 / 4;
        if (format == AV_PIX_FMT_BGR0) {
            for (int channel = 0; channel < 3; ++channel) {
                EXPECT_LE(row[4 * black_x + channel], 2);
                EXPECT_GE(row[4 * white_x + channel], 250);
            }
        } else {
            const unsigned int black = AV_RL16(row + 2 * black_x);
            const unsigned int white = AV_RL16(row + 2 * white_x);
            const unsigned int green_bits = format == AV_PIX_FMT_RGB565LE ? 6 : 5;
            const unsigned int green_mask = (1u << green_bits) - 1;
            const unsigned int color_mask = (1u << (10 + green_bits)) - 1;
            EXPECT_EQ(black & color_mask, 0u);
            // Allow one level of rounding or dithering in each packed channel.
            EXPECT_GE((white >> (5 + green_bits)) & 31u, 30u);
            EXPECT_GE((white >> 5) & green_mask, green_mask - 1);
            EXPECT_GE(white & 31u, 30u);
        }
    }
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

TEST(FFmpegPackage, RoundsUsingTheActiveX87Mode)
{
    const X87RoundingGuard rounding;
    constexpr std::array modes{0x0000u, 0x0400u, 0x0800u, 0x0c00u};
    constexpr std::array positive{2, 2, 3, 2};
    constexpr std::array negative{-2, -3, -2, -2};
    constexpr std::array positive_odd_tie{4, 3, 4, 3};
    constexpr std::array negative_odd_tie{-4, -4, -3, -3};
    for (std::size_t index = 0; index < modes.size(); ++index) {
        SCOPED_TRACE(modes[index]);
        rounding.set(modes[index]);
        EXPECT_EQ(::lrint(2.5), positive[index]);
        EXPECT_EQ(::lrintf(-2.5f), negative[index]);
        EXPECT_EQ(::llrint(2.5), positive[index]);
        EXPECT_EQ(::llrintf(-2.5f), negative[index]);
        EXPECT_EQ(::lrint(3.5), positive_odd_tie[index]);
        EXPECT_EQ(::lrintf(-3.5f), negative_odd_tie[index]);
        EXPECT_EQ(::llrint(3.5), positive_odd_tie[index]);
        EXPECT_EQ(::llrintf(-3.5f), negative_odd_tie[index]);
    }
}

TEST(FFmpegPackage, RoundsValuesBeyondA32BitLong)
{
    const X87RoundingGuard rounding;
    rounding.set(0x0000);
    EXPECT_EQ(::llrint(4294967297.75), 4294967298LL);
    EXPECT_EQ(::llrintf(-4294967296.0f), -4294967296LL);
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
