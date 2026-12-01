cmake_minimum_required(VERSION 3.24)

project(xbdk_cmake_toolchain LANGUAGES C CXX)

add_executable(hello-c ../../samples/hello/main.c)
add_executable(hello-cxx ../../samples/hello++/main.cpp)

include(CheckCSourceCompiles)
check_c_source_compiles([=[
    #include <stdio.h>
    int main(void) { return puts("xbdk"); }
]=] XBDK_CMAKE_CAN_LINK)
if(NOT XBDK_CMAKE_CAN_LINK)
    message(FATAL_ERROR "The Xbox runtime is unavailable during try_compile.")
endif()

option(XBDK_TEST_ZLIB "Exercise discovery of the installed Xbox zlib package" OFF)
if(XBDK_TEST_ZLIB)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(XBOX_ZLIB REQUIRED zlib)
    if(NOT EXISTS "${XBOX_ZLIB_LIBDIR}/libzlib.lib")
        message(FATAL_ERROR "pkg-config did not resolve the installed Xbox zlib archive.")
    endif()
endif()
