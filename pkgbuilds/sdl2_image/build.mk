SOURCES := IMG.c \
           IMG_png.c \
           IMG_bmp.c \
           IMG_gif.c \
           IMG_jpg.c \
           IMG_lbm.c \
           IMG_pcx.c \
           IMG_pnm.c \
           IMG_svg.c \
           IMG_tga.c \
           IMG_tif.c \
           IMG_webp.c \
           IMG_WIC.c \
           IMG_xcf.c \
           IMG_xpm.c \
           IMG_xv.c \
           IMG_xxx.c
OBJECTS := $(SOURCES:.c=.obj)

SDL_IMAGE_FLAGS := -DLOAD_BMP -DLOAD_GIF -DLOAD_JPG -DLOAD_LBM -DLOAD_PCX \
                   -DLOAD_PNG -DLOAD_PNM -DLOAD_SVG -DLOAD_TGA -DLOAD_XCF \
                   -DLOAD_XPM -DLOAD_XV -DLOAD_XXX

libSDL2_image.lib: $(OBJECTS)
	llvm-lib "-out:$@" $^

%.obj: $(SOURCE_DIR)/%.c
	nxdk-cc -O2 $(CPPFLAGS) $(SDL_IMAGE_FLAGS) -c "$<" -o "$@"
