XBE_TITLE = XBDK package smoke tests
SRCS = main.cpp console-serial.c pdclib-file-flush.c $(addsuffix /smoke.cpp,$(GUEST_PACKAGES))
NXDK_CXX = y
GEN_XISO = googletest.iso

PACKAGE_MODULES = gmock
ifneq ($(strip $(GUEST_PACKAGES)),)
include $(addsuffix /guest.mk,$(GUEST_PACKAGES))
endif

include $(NXDK_DIR)/Makefile

PACKAGE_CFLAGS := $(shell pkg-config --cflags $(PACKAGE_MODULES))
NXDK_CXXFLAGS := $(PACKAGE_CFLAGS) $(NXDK_CXXFLAGS)
CXXFLAGS += -std=c++17
LDFLAGS += -safeseh:no $(shell pkg-config --static --libs $(PACKAGE_MODULES))

# Build the SDK's regular-file flush under a separate symbol for the guest.
pdclib-file-flush.c: $(NXDK_DIR)/lib/pdclib/platform/xbox/functions/_PDCLIB/_PDCLIB_flushbuffer.c
	cp "$<" "$@"

pdclib-file-flush.obj: CFLAGS += -D_PDCLIB_flushbuffer=nxdk_flush_regular_file
