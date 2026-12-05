cmake_minimum_required(VERSION 3.24)
project(xbdk_cxx_exception_tests LANGUAGES C CXX)

find_package(XBDK CONFIG REQUIRED)
add_library(exception_thrower STATIC throw.cpp)
target_compile_features(exception_thrower PUBLIC cxx_std_17)
add_executable(cxx_exception_tests main.cpp seh.c)
target_link_libraries(cxx_exception_tests PRIVATE exception_thrower XBDK::Runtime)
xbdk_add_iso(cxx-exceptions TARGET cxx_exception_tests TITLE "XBDK C++ exception tests")
