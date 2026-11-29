#include <stdio.h>

#include <pdclib/_PDCLIB_glue.h>
#include <xboxkrnl/xboxkrnl.h>

int nxdk_flush_regular_file(FILE *stream);

int _PDCLIB_flushbuffer(FILE *stream)
{
    if (stream != stdout && stream != stderr) {
        return nxdk_flush_regular_file(stream);
    }

    // The SDK has no file handles attached to these guest streams.
    size_t written = 0;
    while (written < stream->bufidx) {
        size_t remaining = stream->bufidx - written;
        int count = remaining > 200 ? 200 : (int)remaining;
        DbgPrint("%.*s", count, stream->buffer + written);
        written += count;
    }
    stream->pos.offset += written;
    stream->bufidx = 0;
    return 0;
}
