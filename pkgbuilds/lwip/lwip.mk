# Build lwIP and the SDK's Xbox network integration into one archive.
include $(LWIPDIR)/Filelists.mk

XBDK_NET := $(NXDK_DIR)/lib/net
LWIP_SOURCES := $(COREFILES) $(CORE4FILES) $(CORE6FILES) $(APIFILES) $(MDNSFILES) \
                $(filter-out $(LWIPDIR)/netif/slipif.c,$(NETIFFILES))
XBOX_SOURCES := $(XBDK_NET)/nforceif/src/sys_arch.c \
                $(XBDK_NET)/nvnetdrv/nvnetdrv.c \
                $(XBDK_NET)/nvnetdrv/nvnetdrv_lwip.c \
                $(NXDK_DIR)/lib/nxdk/net.c

SOURCES := $(LWIP_SOURCES) $(XBOX_SOURCES)
OBJECTS := $(notdir $(SOURCES:.c=.obj))
vpath %.c $(sort $(dir $(SOURCES)))

CPPFLAGS += -I$(LWIPDIR)/include -I$(XBDK_NET)/nforceif/include -I$(XBDK_NET)/nvnetdrv

libnxdk_net.lib: $(OBJECTS)
	llvm-lib "-out:$@" $^

%.obj: %.c
	nxdk-cc $(CPPFLAGS) $(CFLAGS) -c "$<" -o "$@"
