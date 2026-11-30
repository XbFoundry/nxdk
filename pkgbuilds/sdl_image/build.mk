SOURCES := $(filter-out $(SOURCE_DIR)/src/IMG_xxx.c,$(wildcard $(SOURCE_DIR)/src/*.c))
OBJECTS := $(notdir $(SOURCES:.c=.obj))

FORMATS := BMP GIF JPG LBM PCX PNG PNM QOI SVG TGA XCF XPM XV
CPPFLAGS += -I$(SOURCE_DIR)/include $(addprefix -DLOAD_,$(FORMATS)) -DSDL_IMAGE_LIBPNG

libSDL3_image.lib: $(OBJECTS)
	llvm-lib "-out:$@" $^

%.obj: $(SOURCE_DIR)/src/%.c
	nxdk-cc -O2 $(CPPFLAGS) -c "$<" -o "$@"
