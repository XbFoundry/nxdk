# libusbohci

Install the `libusbohci` Xbox package for the USB host stack and Xbox
controller (XID) driver. Makefile projects can require it through
`NXDK_PACKAGES`. Installing `sdl` also installs it.

With the installed XBDK CMake toolchain, import the core library or the class
drivers you use. The class-driver targets link the core automatically.

```cmake
find_package(libusbohci CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE libusbohci::hid)
```

The core is available as `libusbohci::libusbohci` in CMake or as the
`libusbohci` pkg-config module. Select class drivers with the corresponding
CMake targets, Makefile options, or pkg-config modules.

| Makefile option          | CMake target       | pkg-config module |
|--------------------------|--------------------|-------------------|
| `NXDK_USB_ENABLE_CDC=y`  | `libusbohci::cdc`  | `libusbohci-cdc`  |
| `NXDK_USB_ENABLE_HID=y`  | `libusbohci::hid`  | `libusbohci-hid`  |
| `NXDK_USB_ENABLE_MSC=y`  | `libusbohci::msc`  | `libusbohci-msc`  |
| `NXDK_USB_ENABLE_UAC=y`  | `libusbohci::uac`  | `libusbohci-uac`  |
| `NXDK_USB_ENABLE_UVC=y`  | `libusbohci::uvc`  | `libusbohci-uvc`  |

The package builds the libraries with the SDK's USB configuration. Rebuild
the package when changing compile-time settings such as the USB memory pool
or the maximum number of XID devices.
