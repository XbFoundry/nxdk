XBE_TITLE = nxdk\ sample\ -\ SDL3_ttf
XBE_TITLE_ID = 0x5842444B
GEN_XISO = $(XBE_TITLE).iso
SRCS = $(CURDIR)/main.c
NXDK_DIR ?= $(CURDIR)/../..
NXDK_PACKAGES = SDL3_ttf

include $(NXDK_DIR)/Makefile

$(GEN_XISO): $(OUTPUT_DIR)/vegur-regular.ttf
$(OUTPUT_DIR)/vegur-regular.ttf: $(CURDIR)/vegur-regular.ttf | $(OUTPUT_DIR)
	$(VE)cp "$<" "$@"
