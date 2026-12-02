#include <stddef.h>
#include <stdio.h>

#include <jpeglib.h>

int main(void)
{
    struct jpeg_decompress_struct decoder;
    struct jpeg_error_mgr errors;

    decoder.err = jpeg_std_error(&errors);
    jpeg_create_decompress(&decoder);
    jpeg_destroy_decompress(&decoder);
    return 0;
}
