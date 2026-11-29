ZLIB_SOURCES := adler32.c crc32.c deflate.c infback.c inffast.c inflate.c inftrees.c trees.c zutil.c
ZLIB_OBJECTS := $(ZLIB_SOURCES:.c=.obj)

libzlib.lib: $(ZLIB_OBJECTS)
	llvm-lib "-out:$@" $^

%.obj: $(ZLIB_DIR)/%.c
	nxdk-cc $(CFLAGS) -DZ_SOLO -c "$<" -o "$@"
