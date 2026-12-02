# zlib

Install the `zlib` Xbox package. With the installed XBDK CMake toolchain, use
config mode so the package supplies the `Z_SOLO` definition required by its
headers and archive.

```cmake
find_package(ZLIB CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE ZLIB::ZLIB)
```

Other build systems can use the `zlib` pkg-config module.
