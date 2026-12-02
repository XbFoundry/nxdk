#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>

int main(void)
{
    return avcodec_find_decoder(AV_CODEC_ID_H264) == NULL || !avformat_version() || !avutil_version() || !swresample_version() || !swscale_version();
}
