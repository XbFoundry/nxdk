# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.25)
project(cmcp_xbox LANGUAGES C)

set(PCRE2_BUILD_PCRE2GREP OFF CACHE BOOL "" FORCE)
set(PCRE2_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(PCRE2_SUPPORT_JIT OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
add_subdirectory("${PCRE2_SOURCE_DIR}" pcre2 EXCLUDE_FROM_ALL)
set_target_properties(pcre2-8-static pcre2-posix-static PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES)
find_package(lwIP CONFIG REQUIRED)

configure_file(xbox-threads.h compat/pthread.h COPYONLY)
set(_cmcp_sources
    json rpc schema schema_check schema_format schema_regex types era sha256 seal
    http_modern http_parser xheader server worker mrtr subscriptions uri_template transport_http)
list(TRANSFORM _cmcp_sources PREPEND "${CMCP_SOURCE_DIR}/src/")
list(TRANSFORM _cmcp_sources APPEND ".c")

add_library(cmcp STATIC xbox-json-number.c ${_cmcp_sources})
target_compile_definitions(cmcp PRIVATE
    xbox_json_read_number=cmcp_xbox_json_read_number
    xbox_json_write_number=cmcp_xbox_json_write_number)
target_compile_features(cmcp PRIVATE c_std_11)
target_compile_definitions(cmcp PRIVATE PCRE2_STATIC strcasecmp=_stricmp strncasecmp=_strnicmp)
target_include_directories(cmcp PRIVATE "${CMCP_SOURCE_DIR}/include" "${CMAKE_CURRENT_BINARY_DIR}/compat")
target_include_directories(cmcp PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${YYJSON_SOURCE_DIR}/src")
target_link_libraries(cmcp PRIVATE lwIP::lwIP pcre2-posix-static pcre2-8-static)

# Archive the private regex implementation into the installed library.
find_program(LLVM_LIB NAMES llvm-lib REQUIRED)
add_custom_target(cmcp-archive
    COMMAND "${LLVM_LIB}" "/out:${CMAKE_CURRENT_BINARY_DIR}/cmcp-xbox.lib"
        "$<TARGET_FILE:cmcp>" "$<TARGET_FILE:pcre2-posix-static>" "$<TARGET_FILE:pcre2-8-static>"
    DEPENDS cmcp pcre2-posix-static pcre2-8-static
    COMMENT "Combining cMCP and PCRE2 for the Xbox package"
    VERBATIM)
