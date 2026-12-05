// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace mcp::server {
class Server;
}

inline constexpr std::size_t MCP_HTTP_HEADER_LIMIT = 4096;
inline constexpr std::size_t MCP_BODY_LIMIT = 32768;

bool valid_bearer_token(std::string_view token);

// Synchronous Streamable HTTP over the Xbox lwIP sockets. The server and token
// are borrowed and must outlive this listener.
class HttpServer {
  public:
    HttpServer(mcp::server::Server &server, const char *ip, uint16_t port, std::string_view token);
    ~HttpServer();
    HttpServer(const HttpServer &) = delete;
    HttpServer &operator=(const HttpServer &) = delete;

    bool is_open() const { return listener_ >= 0; }
    // Return 1 after handling a connection, 0 on idle timeout, or -1 on listener failure.
    int serve(unsigned int wait_ms);

  private:
    int receive_request(int socket, char *&body, const char *&protocol);

    mcp::server::Server &server_;
    std::string_view token_;
    int listener_ = -1;
    char request_[MCP_HTTP_HEADER_LIMIT + MCP_BODY_LIMIT + 1];
};
