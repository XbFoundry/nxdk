SOURCES := SDL_hashtable.c \
           SDL_hashtable_ttf.c \
           SDL_gpu_textengine.c \
           SDL_renderer_textengine.c \
           SDL_surface_textengine.c \
           SDL_ttf.c
OBJECTS := $(SOURCES:.c=.obj)

CPPFLAGS += -I$(SOURCE_DIR)/include

libSDL3_ttf.lib: $(OBJECTS)
	llvm-lib "-out:$@" $^

%.obj: $(SOURCE_DIR)/src/%.c
	nxdk-cc -O2 $(CPPFLAGS) -c "$<" -o "$@"
