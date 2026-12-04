# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.25)
project(embedmcp_xbox LANGUAGES C)

configure_file(xbox-threads.h compat/pthread.h COPYONLY)
set(_embedmcp_sources
    embed_mcp.c
    cjson/cJSON.c
    hal/hal_common.c
    protocol/jsonrpc.c
    protocol/mcp_protocol.c
    protocol/message.c
    protocol/protocol_state.c
    tools/file_resource_handler.c
    tools/resource_interface.c
    tools/resource_registry.c
    tools/resource_template.c
    tools/tool_interface.c
    tools/tool_registry.c
    utils/base64.c
    utils/error_codes.c
    utils/logging.c)
list(TRANSFORM _embedmcp_sources PREPEND "${EMBEDMCP_SOURCE_DIR}/embed_mcp/")

add_library(embedmcp STATIC xbox-platform.c xbox-json-number.c ${_embedmcp_sources})
target_compile_definitions(embedmcp PRIVATE
    xbox_json_read_number=embedmcp_xbox_json_read_number
    xbox_json_write_number=embedmcp_xbox_json_write_number)
target_compile_features(embedmcp PRIVATE c_std_11)
target_compile_definitions(embedmcp PRIVATE CJSON_NESTING_LIMIT=32)
target_include_directories(embedmcp PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${YYJSON_SOURCE_DIR}/src"
    "${EMBEDMCP_SOURCE_DIR}/embed_mcp"
    "${EMBEDMCP_SOURCE_DIR}/embed_mcp/cjson"
    "${CMAKE_CURRENT_BINARY_DIR}/compat")
