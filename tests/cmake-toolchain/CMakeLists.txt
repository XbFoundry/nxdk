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

# Projects that select policies through 3.23 use legacy whole-project propagation.
cmake_policy(PUSH)
cmake_policy(VERSION 3.23)
try_compile(XBDK_CMAKE_CAN_BUILD_PROJECT
    "${CMAKE_CURRENT_BINARY_DIR}/try-project" "${CMAKE_CURRENT_SOURCE_DIR}/try-project" xbdk_try_project
    CMAKE_FLAGS "-DXBDK_EXPECTED_BUILD_ROOT:PATH=${XBDK_BUILD_ROOT}"
    OUTPUT_VARIABLE _project_output)
cmake_policy(POP)
if(NOT XBDK_CMAKE_CAN_BUILD_PROJECT)
    message(FATAL_ERROR "The Xbox runtime is unavailable to a whole-project try_compile:\n${_project_output}")
endif()

option(XBDK_TEST_ZLIB "Exercise discovery of the installed Xbox zlib package" OFF)
if(XBDK_TEST_ZLIB)
    find_path(XBOX_ZLIB_INCLUDE_DIR NAMES zlib.h REQUIRED)
    find_library(XBOX_ZLIB_ARCHIVE NAMES zlib REQUIRED)
    if(NOT XBOX_ZLIB_ARCHIVE STREQUAL "${_xbdk_prefix}/lib/libzlib.lib")
        message(FATAL_ERROR "find_library did not resolve the installed Xbox zlib archive: ${XBOX_ZLIB_ARCHIVE}")
    endif()

    find_package(PkgConfig REQUIRED)
    pkg_check_modules(XBOX_ZLIB REQUIRED zlib)
    if(NOT EXISTS "${XBOX_ZLIB_LIBDIR}/libzlib.lib")
        message(FATAL_ERROR "pkg-config did not resolve the installed Xbox zlib archive.")
    endif()
endif()
