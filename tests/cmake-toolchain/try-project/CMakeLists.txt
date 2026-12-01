cmake_minimum_required(VERSION 3.23)
project(xbdk_try_project LANGUAGES C)

if(XBDK_EXPECTED_BUILD_ROOT AND NOT XBDK_BUILD_ROOT STREQUAL XBDK_EXPECTED_BUILD_ROOT)
    message(FATAL_ERROR "The compiler probe must use the parent XBDK build root.")
endif()

add_executable(try-project main.c)
