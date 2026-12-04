XBE_TITLE = XBDK package smoke tests
XBE_TITLE_ID = 0x58424413
SRCS = main.cpp console-serial.c pdclib-file-flush.c $(addsuffix /smoke.cpp,$(GUEST_PACKAGES))
NXDK_CXX = y
GEN_XISO = googletest.iso

PACKAGE_MODULES = gmock
ifneq ($(strip $(GUEST_PACKAGES)),)
include $(addsuffix /guest.mk,$(GUEST_PACKAGES))
endif

NXDK_PACKAGES = $(PACKAGE_MODULES)
include $(NXDK_DIR)/Makefile

CXXFLAGS += -std=c++17
LDFLAGS += -safeseh:no

# Build the SDK's regular-file flush under a separate symbol for the guest.
pdclib-file-flush.c: $(NXDK_DIR)/lib/pdclib/platform/xbox/functions/_PDCLIB/_PDCLIB_flushbuffer.c
	cp "$<" "$@"

pdclib-file-flush.obj: CFLAGS += -D_PDCLIB_flushbuffer=nxdk_flush_regular_file

define stage-guest-asset
$(GEN_XISO): $(OUTPUT_DIR)/$(notdir $(1))
$(OUTPUT_DIR)/$(notdir $(1)): $(1) | $(OUTPUT_DIR)
	$$(VE)cp "$$<" "$$@"
endef
$(foreach asset,$(GUEST_ASSETS),$(eval $(call stage-guest-asset,$(asset))))
