// SPDX-License-Identifier: MIT

#include "files.hpp"
#include "http.hpp"
#include "../quit.h"

#include <cxxmcp/server/server.hpp>
#include <hal/debug.h>
#include <hal/video.h>
#include <hal/xbox.h>
#include <lwip/netif.h>
#include <nxdk/configsector.h>
#include <nxdk/mount.h>
#include <nxdk/net.h>

#include <stdio.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

static constexpr uint16_t MCP_PORT = 8765;

#define OBJECT "{\"type\":\"object\",\"additionalProperties\":false"
#define PROPERTIES OBJECT ",\"properties\":{"
#define ROOT "\"root\":{\"enum\":[\"apps\",\"logs\",\"saves\",\"title_data\"]}"
#define PATH ",\"path\":{\"type\":\"string\"}"
#define OFFSET ",\"offset\":{\"type\":\"integer\",\"minimum\":0,\"maximum\":4294967295}"
#define APP "\"app\":{\"type\":\"string\",\"description\":\"Deployment folder name\"}"
#define PARTITION ",\"partition\":{\"enum\":[\"E\",\"F\",\"G\"],\"default\":\"E\",\"description\":\"Deployment or apps partition\"}"

static ToolResult console_info(const Json &, AppContext &app)
{
    ULARGE_INTEGER free_bytes;
    if (!GetDiskFreeSpaceExA("E:\\", &free_bytes, NULL, NULL)) {
        return ToolResult::error_text("Could not query free space on E:.");
    }
    return structured({{"platform", "original-xbox"}, {"ipv4", app.ip}, {"uptime_ms", GetTickCount()}, {"free_bytes", free_bytes.QuadPart}, {"file_chunk_bytes", FILE_CHUNK}});
}

static const struct {
    const char *name;
    const char *description;
    const char *schema;
    ToolResult (*handler)(const Json &, AppContext &);
} tools[] = {
    {"console_info", "Get the Xbox IP address, uptime, free space and transfer chunk limit.",
     OBJECT "}", console_info},
    {"list_partitions", "List mounted hard-disk partitions, their total and free bytes, and deployment eligibility.",
     OBJECT "}", list_partitions},
    {"list_files", "List a page of files and directories. Use next_offset to fetch the next page.",
     PROPERTIES ROOT PARTITION PATH OFFSET "},\"required\":[\"root\"]}", list_files},
    {"directory_size", "Sum logical file bytes recursively in a directory and count the files and subdirectories. Select a named root or a mounted partition.",
     PROPERTIES ROOT PATH ",\"partition\":{\"type\":\"string\",\"pattern\":\"^[A-Z]$\",\"description\":\"Hard-disk drive letter\"}}}", directory_size},
    {"read_file", "Read one binary chunk as base64. Use next_offset until eof is true.",
     PROPERTIES ROOT PARTITION PATH OFFSET "},\"required\":[\"root\",\"path\"]}", read_file},
    {"tail_log", "Read up to the last 8192 bytes of a UTF-8 log under the logs root.",
     PROPERTIES "\"path\":{\"type\":\"string\"}},\"required\":[\"path\"]}", tail_log},
    {"upload_file", "Write or retry a base64 chunk in a pending deployment. Start each file at offset zero.",
     PROPERTIES APP PARTITION PATH OFFSET ",\"size\":{\"type\":\"integer\",\"minimum\":0,\"maximum\":4294967295},"
                                          "\"data\":{\"type\":\"string\"}},\"required\":[\"app\",\"path\",\"offset\",\"size\",\"data\"]}",
     upload_file},
    {"finish_install", "Mark a deployment ready after uploading all files including default.xbe.",
     PROPERTIES APP PARTITION "},\"required\":[\"app\"]}", finish_install},
    {"launch_app", "Start a ready deployment. This closes the MCP server and switches to the XBE.",
     PROPERTIES APP PARTITION "},\"required\":[\"app\"]}", launch_app},
};

[[noreturn]] static void fail(const char *message)
{
    debugPrint("%s\n", message);
    DbgPrint("XBDK MCP: %s\n", message);
    while (true) {
        sampleQuitDelay(1000);
    }
}

static std::optional<std::string> load_token()
{
    FILE *file = fopen(MCP_HOME "\\token.txt", "rb");
    if (!file) {
        return std::nullopt;
    }
    char input[132];
    size_t length = fread(input, 1, sizeof(input), file);
    bool complete = !ferror(file) && feof(file);
    fclose(file);
    if (!complete || length >= sizeof(input)) {
        return std::nullopt;
    }
    std::string_view token(input, length);
    while (!token.empty() && (token.back() == '\r' || token.back() == '\n')) {
        token.remove_suffix(1);
    }
    if (!valid_bearer_token(token)) {
        return std::nullopt;
    }
    return std::string(token);
}

static bool start_network(void)
{
    nx_net_parameters_t network{};
    network.ipv4_mode = NX_NET_DHCP;
    nxdk_network_config_sector_t saved{};
    if (nxLoadNetworkConfig(&saved)) {
        if (saved.dhcpFlags & NXDK_NETWORK_CONFIG_MANUAL_IP) {
            network.ipv4_mode = NX_NET_STATIC;
            network.ipv4_ip = saved.manual.ip;
            network.ipv4_netmask = saved.manual.subnetMask;
            network.ipv4_gateway = saved.manual.defaultGateway;
        }
        if (saved.dhcpFlags & NXDK_NETWORK_CONFIG_MANUAL_DNS) {
            network.ipv4_dns1 = saved.manual.primaryDns;
            network.ipv4_dns2 = saved.manual.secondaryDns;
        }
    }
    int status = nxNetInit(&network);
    if (status != 0) {
        DbgPrint("XBDK MCP: nxNetInit returned %d\n", status);
        return false;
    }
    return netif_default && !ip4_addr_isany_val(*netif_ip4_addr(netif_default));
}

int main(void)
{
    XVideoSetMode(640, 480, 32, REFRESH_DEFAULT);
    debugPrint("XBDK MCP Developer Server\n\n");
    if (!nxIsDriveMounted('E') && !nxMountDrive('E', "\\Device\\Harddisk0\\Partition1\\")) {
        fail("Could not mount the Xbox data partition as E:.");
    }
    if (!ensure_directory(MCP_HOME) || !ensure_directory(MCP_APPS) || !ensure_directory(MCP_LOGS)) {
        fail("Could not prepare E:\\xbdk-mcp on the Xbox hard drive.");
    }
    const auto token = load_token();
    if (!token) {
        fail("Place a bearer token in E:\\xbdk-mcp\\token.txt\n"
             "and restart the app. See samples/mcp/README.md.");
    }
    debugPrint("Connecting to the network...\n");
    if (!start_network()) {
        fail("Could not configure IPv4 networking.");
    }
    char ip[16];
    ip4addr_ntoa_r(netif_ip4_addr(netif_default), ip, sizeof(ip));
    auto app = std::make_unique<AppContext>();
    app->ip = ip;

    mcp::server::ServerBuilder builder;
    builder.name(MCP_SERVER_NAME).version(MCP_SERVER_VERSION);
    for (const auto &tool : tools) {
        mcp::protocol::ToolDefinition definition;
        definition.name = tool.name;
        definition.description = tool.description;
        definition.input_schema = Json::parse(tool.schema);
        builder.add_tool(std::move(definition), [handler = tool.handler, &app](const mcp::server::ToolContext &context) {
            return handler(context.arguments, *app);
        });
    }
    auto server = builder.build();
    if (!server) {
        fail("Could not register the MCP tools.");
    }
    auto http = std::make_unique<HttpServer>(**server, ip, MCP_PORT, *token);
    if (!http->is_open()) {
        fail("Could not start the MCP listener.");
    }
    debugPrint("http://%s:%u/mcp\n\nUse a trusted development network.\n", ip, MCP_PORT);
    DbgPrint("XBDK MCP listening at http://%s:%u/mcp\n", ip, MCP_PORT);
    while (http->serve(16) >= 0) {
        sampleQuitPoll();
        if (app->launch_path[0]) {
            debugPrint("Launching %s\n", app->launch_path);
            /* Give TCP time to deliver the response before the Xbox switches titles. */
            sampleQuitDelay(500);
            XLaunchXBE(app->launch_path);
            app->launch_path[0] = '\0';
            debugPrint("Launch failed. The MCP server is still running.\n");
        }
    }
    http.reset();
    nxNetShutdown();
    fail("The MCP listener stopped.");
}
