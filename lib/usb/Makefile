# Map the SDK's USB class flags to the installed static archives.
NXDK_USB_MODULES := $(if $(NXDK_USB_ENABLE_CDC),libusbohci-cdc) \
                    $(if $(NXDK_USB_ENABLE_HID),libusbohci-hid) \
                    $(if $(NXDK_USB_ENABLE_MSC),libusbohci-msc) \
                    $(if $(NXDK_USB_ENABLE_UAC),libusbohci-uac) \
                    $(if $(NXDK_USB_ENABLE_UVC),libusbohci-uvc)

NXDK_REQUESTED_USB_MODULES := $(strip $(filter libusbohci libusbohci-%,$(NXDK_PACKAGES)) $(NXDK_USB_MODULES))
ifneq ($(NXDK_REQUESTED_USB_MODULES),)
ifeq ($(shell $(NXDK_PKG_CONFIG) --exists $(NXDK_REQUESTED_USB_MODULES) && echo y),)
$(error Install the libusbohci Xbox package and set XBOX_PACKAGE_PREFIX to its installation prefix)
endif
else ifneq ($(XBOX_PACKAGE_PREFIX),)
# Preserve implicit USB support when the core package is available.
NXDK_USB_MODULES := $(shell $(NXDK_PKG_CONFIG) --exists libusbohci && echo libusbohci)
endif
