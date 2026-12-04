// SPDX-License-Identifier: MIT

#pragma once

#include <cxxmcp/server/authoring.hpp>
#include <cxxmcp/server/stdio_transport.hpp>

#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

namespace cxxmcp_smoke {

struct Echo {
    std::string text;
    double amount;
};

} // namespace cxxmcp_smoke

CXXMCP_REFLECT(cxxmcp_smoke::Echo, text, amount)

namespace cxxmcp_smoke {

inline bool run_session()
{
    // Feed a full MCP session through the library's stream transport.
    std::istringstream requests(
        R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"guest","version":"1.0"}}})"
        "\n"
        R"({"jsonrpc":"2.0","method":"notifications/initialized"})"
        "\n"
        R"({"jsonrpc":"2.0","id":2,"method":"tools/list"})"
        "\n"
        R"({"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"echo","arguments":{"text":"xbox","amount":1.25e-2}}})"
        "\n"
        R"({"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"fails","arguments":{"text":"xbox","amount":1.25e-2}}})"
        "\n");
    std::ostringstream responses;
    mcp::server::App::Builder app;
    app.name("xbdk-cxxmcp-smoke")
        .version("1.0")
        .transport(std::make_unique<mcp::server::StdioTransport>(requests, responses))
        .tool<Echo, Echo>("echo", [](const Echo &args) { return args; })
        .tool<Echo, Echo>("fails", [](const Echo &) -> Echo { throw std::runtime_error("guest handler failure"); });
    if (app.run() != 0) {
        return false;
    }

    bool initialized = false;
    bool listed = false;
    bool echoed = false;
    bool reported_error = false;
    std::istringstream replies(responses.str());
    for (std::string line; std::getline(replies, line);) {
        const auto reply = mcp::protocol::Json::parse(line);
        const auto result = reply.value("result", mcp::protocol::Json::object());
        switch (reply.value("id", 0)) {
        case 1:
            initialized = result.at("serverInfo").at("name") == "xbdk-cxxmcp-smoke";
            break;
        case 2:
            listed = result.at("tools").size() == 2;
            break;
        case 3: {
            const auto &echo = result.at("structuredContent");
            echoed = echo.at("text") == "xbox" && echo.at("amount") == 0.0125;
            break;
        }
        case 4:
            reported_error = (reply.contains("error") || result.value("isError", false)) &&
                             line.find("guest handler failure") != std::string::npos;
            break;
        }
    }
    return initialized && listed && echoed && reported_error;
}

inline bool task_timestamp()
{
    mcp::server::TaskOperationProcessorOptions options;
    options.worker_count = 1;
    mcp::server::TaskOperationProcessor processor(options);
    const auto created = processor.submit_operation({"guest-task", {}, {}}, [](const auto &) {
        return mcp::protocol::Json::object();
    });
    processor.stop();
    if (!created) {
        return false;
    }
    const auto &timestamp = created->task.created_at;
    return timestamp.size() == 20 && timestamp[4] == '-' && timestamp[10] == 'T' && timestamp.back() == 'Z';
}

} // namespace cxxmcp_smoke
