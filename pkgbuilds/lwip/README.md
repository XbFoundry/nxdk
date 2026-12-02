# lwIP

Install the `lwip` Xbox package to build applications that use Ethernet. Makefile
projects can require the package with `NXDK_NET=y` or by adding `lwip` to
`NXDK_PACKAGES`. With the installed XBDK CMake toolchain, use:

```cmake
find_package(lwIP CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE lwIP::lwIP)
```

Other build systems can use the `lwip` pkg-config module through
`nxdk-pkg-config`.

The package ships `libnxdk_net.lib`, including `nxNetInit()` and the Xbox Ethernet
driver. It enables IPv4 IGMP, multicast DNS responses and service discovery, and
the `SO_RCVTIMEO` and `SO_RCVBUF` socket options. Initialize the network before
starting mDNS, and hold the TCP/IP core lock while calling the mDNS APIs.

Build all lwIP consumers with the headers and `lwipopts.h` from the same
package as the archive. Compile-time options affect the layout of public lwIP
structures.
