SOURCES := png.c \
           pngerror.c \
           pngget.c \
           pngmem.c \
           pngpread.c \
           pngread.c \
           pngrio.c \
           pngrtran.c \
           pngrutil.c \
           pngset.c \
           pngtrans.c \
           pngwio.c \
           pngwrite.c \
           pngwtran.c \
           pngwutil.c
OBJECTS := $(SOURCES:.c=.obj)

libpng.lib: $(OBJECTS)
	llvm-lib "-out:$@" $^

%.obj: $(SOURCE_DIR)/%.c
	nxdk-cc -O2 $(CPPFLAGS) -c "$<" -o "$@"
