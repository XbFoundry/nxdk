# libusbohci

Install the `libusbohci` Xbox package for the USB host stack and Xbox
controller (XID) driver. Makefile projects can require it through
`NXDK_PACKAGES`. Installing `sdl` also installs it.

For CMake projects, add the `libusbohci` pkg-config module to each target that
uses USB. Select a class-driver module from the table below if needed.

```cmake
find_package(PkgConfig REQUIRED)
pkg_check_modules(USB REQUIRED IMPORTED_TARGET libusbohci)
target_link_libraries(my_app PRIVATE PkgConfig::USB)
```

On MSYS2 UCRT64, use native `pkgconf` with native Windows CMake. After setting
up the SDK and installing `libusbohci`, run these commands from your project
directory:

```bash
(
    export NXDK_DIR="$(cygpath -m "$NXDK_DIR")"
    export PKG_CONFIG_PATH=
    export PKG_CONFIG_LIBDIR="$(cygpath -m "$XBOX_PACKAGE_PREFIX/lib/pkgconfig")"
    nxdk-cmake -S . -B build -G 'Unix Makefiles' \
        "-DPKG_CONFIG_EXECUTABLE=$(cygpath -m "$(command -v pkgconf)")" &&
        cmake --build build
)
```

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
