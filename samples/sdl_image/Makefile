XBE_TITLE = nxdk\ sample\ -\ SDL3_image
XBE_TITLE_ID = 0x5842444B
GEN_XISO = $(XBE_TITLE).iso
SRCS = $(CURDIR)/main.c
NXDK_DIR ?= $(CURDIR)/../..
NXDK_PACKAGES = SDL3_image

include $(NXDK_DIR)/Makefile

TARGET += $(OUTPUT_DIR)/testimg.jpg
$(GEN_XISO): $(OUTPUT_DIR)/testimg.jpg
$(OUTPUT_DIR)/testimg.jpg: $(CURDIR)/testimg.jpg $(OUTPUT_DIR)
	$(VE)cp '$<' '$@'
