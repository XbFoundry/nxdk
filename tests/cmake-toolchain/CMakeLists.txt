cmake_minimum_required(VERSION 3.18)

# Compiler checks need to work before an Xbox executable can be linked.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
project(xbdk_cmake_toolchain LANGUAGES C CXX)

add_executable(hello-c ../../samples/hello/main.c)
add_executable(hello-cxx ../../samples/hello++/main.cpp)
