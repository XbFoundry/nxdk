cmake_minimum_required(VERSION 3.24)
project(xbdk_cmake_package_tests LANGUAGES C CXX)

foreach(package IN LISTS XBDK_CMAKE_PACKAGE_TESTS)
    add_subdirectory("../${package}/cmake" "${package}")
endforeach()
