// SPDX-License-Identifier: MIT

#pragma once

#include <cxxmcp/protocol/tool.hpp>
#include <windows.h>

#define MCP_HOME "E:\\xbdk-mcp"
#define MCP_APPS MCP_HOME "\\apps"
#define MCP_LOGS MCP_HOME "\\logs"

inline constexpr unsigned int FILE_CHUNK = 8192;
inline constexpr unsigned int BASE64_CAPACITY = (FILE_CHUNK + 2) / 3 * 4 + 1;

using mcp::protocol::Json;
using mcp::protocol::ToolResult;

struct AppContext {
    const char *ip;
    char launch_path[MAX_PATH];
    unsigned char chunk[FILE_CHUNK];
    char encoded[BASE64_CAPACITY];
};

bool ensure_directory(const char *path);
ToolResult structured(Json value);
ToolResult list_files(const Json &args, AppContext &app);
ToolResult read_file(const Json &args, AppContext &app);
ToolResult tail_log(const Json &args, AppContext &app);
ToolResult upload_file(const Json &args, AppContext &app);
ToolResult finish_install(const Json &args, AppContext &app);
ToolResult launch_app(const Json &args, AppContext &app);
