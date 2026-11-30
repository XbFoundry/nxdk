# libusbohci

Install the `libusbohci` Xbox package for the USB host stack and Xbox
controller (XID) driver. Makefile projects can require it through
`NXDK_PACKAGES`. Installing `sdl` also installs it.

For CMake projects, link the `libusbohci` pkg-config module to the targets that
use USB, or select a class-driver module from the table below.

The existing Makefile options select the corresponding class-driver archives.

| Makefile option         | pkg-config module |
|-------------------------|-------------------|
| `NXDK_USB_ENABLE_CDC=y` | `libusbohci-cdc`  |
| `NXDK_USB_ENABLE_HID=y` | `libusbohci-hid`  |
| `NXDK_USB_ENABLE_MSC=y` | `libusbohci-msc`  |
| `NXDK_USB_ENABLE_UAC=y` | `libusbohci-uac`  |
| `NXDK_USB_ENABLE_UVC=y` | `libusbohci-uvc`  |

The package builds the libraries with the SDK's USB configuration. Rebuild
the package when changing compile-time settings such as the USB memory pool
or the maximum number of XID devices.
