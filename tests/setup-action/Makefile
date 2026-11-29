XBE_TITLE = XBDK setup action smoke test
SRCS = main.c
GEN_XISO = smoke.iso

include $(NXDK_DIR)/Makefile

NXDK_CFLAGS += $(shell pkg-config --cflags xbdk-setup-smoke)
