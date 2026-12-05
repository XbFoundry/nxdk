// SPDX-License-Identifier: MIT

#include "http.hpp"

#include <cxxmcp/protocol/serialization.hpp>
#include <cxxmcp/server/server.hpp>
#include <lwip/inet.h>
#include <lwip/sockets.h>
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace {

namespace rpc = mcp::protocol;

constexpr unsigned int CLIENT_TIMEOUT_MS = 5000;
constexpr size_t RESPONSE_LIMIT = 65536;
constexpr int JSON_DEPTH_LIMIT = 16;
constexpr size_t RPC_ID_LIMIT = 256;

static bool word_character(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
           c == '-' || c == '_';
}

static bool decimal(std::string_view text, uint32_t *value)
{
    if (text.empty()) {
        return false;
    }
    *value = 0;
    for (char c : text) {
        unsigned int digit = (unsigned int)(c - '0');
        if (digit > 9 || *value > (UINT32_MAX - digit) / 10) {
            return false;
        }
        *value = *value * 10 + digit;
    }
    return true;
}

static void lowercase(char *text)
{
    for (; *text; ++text) {
        if (*text >= 'A' && *text <= 'Z') {
            *text += 'a' - 'A';
        }
    }
}

/* Numeric authorities also work through xemu's localhost port forwarding. */
static bool numeric_host(std::string_view host)
{
    for (unsigned int i = 0; i < 4; ++i) {
        auto digits = host.substr(0, host.find_first_not_of("0123456789"));
        uint32_t octet;
        if (digits.size() > 3 || !decimal(digits, &octet) || octet > 255) {
            return false;
        }
        host.remove_prefix(digits.size());
        if (i < 3) {
            if (host.empty() || host.front() != '.') {
                return false;
            }
            host.remove_prefix(1);
        }
    }
    if (!host.empty() && host.front() == ':') {
        uint32_t port;
        return decimal(host.substr(1), &port) && port > 0 && port <= UINT16_MAX;
    }
    return host.empty();
}

static bool authorize(std::string_view header, std::string_view token)
{
    constexpr std::string_view scheme = "Bearer ";
    if (header.substr(0, scheme.size()) != scheme) {
        return false;
    }
    header.remove_prefix(scheme.size());
    if (header.size() != token.size()) {
        return false;
    }
    unsigned int difference = 0;
    for (size_t i = 0; i < token.size(); ++i) {
        difference |= (unsigned char)header[i] ^ (unsigned char)token[i];
    }
    return difference == 0;
}

int parse_http_request(char *headers, std::string_view token, size_t &length, const char *&protocol)
{
    char *end = strstr(headers, "\r\n");
    if (!end) {
        return 400;
    }
    *end = '\0';
    char *path = strchr(headers, ' ');
    if (!path) {
        return 400;
    }
    *path++ = '\0';
    char *version = strchr(path, ' ');
    if (!version || strcmp(version + 1, "HTTP/1.1") != 0) {
        return 400;
    }
    *version = '\0';

    std::optional<std::string_view> host;
    std::optional<std::string_view> authorization;
    std::optional<std::string_view> content_type;
    std::optional<std::string_view> content_length;
    std::optional<std::string_view> protocol_version;
    char *line = end + 2;
    while (*line) {
        end = strstr(line, "\r\n");
        if (!end) {
            return 400;
        }
        if (end == line) {
            break;
        }
        *end = '\0';
        char *value = strchr(line, ':');
        if (!value || value == line) {
            return 400;
        }
        *value++ = '\0';
        for (const char *name = line; *name; ++name) {
            if (!word_character(*name)) {
                return 400;
            }
        }
        lowercase(line);
        while (*value == ' ' || *value == '\t') {
            ++value;
        }
        char *last = end;
        while (last > value && (last[-1] == ' ' || last[-1] == '\t')) {
            *--last = '\0';
        }
        for (const char *c = value; *c; ++c) {
            if (((unsigned char)*c < 32 && *c != '\t') || *c == 127) {
                return 400;
            }
        }
        if (strcmp(line, "origin") == 0) {
            return 403;
        }
        if (strcmp(line, "transfer-encoding") == 0 || strcmp(line, "expect") == 0) {
            return 400;
        }

        std::optional<std::string_view> *field = nullptr;
        if (strcmp(line, "host") == 0) {
            field = &host;
        } else if (strcmp(line, "authorization") == 0) {
            field = &authorization;
        } else if (strcmp(line, "content-type") == 0) {
            field = &content_type;
        } else if (strcmp(line, "content-length") == 0) {
            field = &content_length;
        } else if (strcmp(line, "mcp-protocol-version") == 0) {
            field = &protocol_version;
        }
        if (field) {
            if (*field) {
                return 400;
            }
            field->emplace(value, last - value);
        }
        line = end + 2;
    }

    if (!host || !numeric_host(*host)) {
        return 403;
    }
    if (strcmp(path, "/mcp") != 0) {
        return 404;
    }
    if (!authorization || !authorize(*authorization, token)) {
        return 401;
    }
    if (protocol_version && !mcp::protocol::is_supported_protocol_version(*protocol_version)) {
        return 400;
    }
    if (strcmp(headers, "POST") != 0) {
        return 405;
    }
    constexpr std::string_view json_content_type = "application/json";
    if (!content_type || content_type->substr(0, content_type->find(';')) != json_content_type) {
        return 415;
    }
    if (!content_length) {
        return 411;
    }
    uint32_t size;
    if (!decimal(*content_length, &size) || size == 0) {
        return 400;
    }
    if (size > MCP_BODY_LIMIT) {
        return 413;
    }
    length = size;
    protocol = protocol_version ? protocol_version->data() : nullptr;
    return 200;
}

const char *http_status(int status)
{
    switch (status) {
    case 200:
        return "200 OK";
    case 202:
        return "202 Accepted";
    case 400:
        return "400 Bad Request";
    case 401:
        return "401 Unauthorized";
    case 403:
        return "403 Forbidden";
    case 404:
        return "404 Not Found";
    case 405:
        return "405 Method Not Allowed";
    case 408:
        return "408 Request Timeout";
    case 411:
        return "411 Length Required";
    case 413:
        return "413 Content Too Large";
    case 415:
        return "415 Unsupported Media Type";
    case 431:
        return "431 Request Header Fields Too Large";
    default:
        return "500 Internal Server Error";
    }
}

static int socket_ready(int socket, bool writing, unsigned int wait_ms)
{
    fd_set set;
    FD_ZERO(&set);
    FD_SET(socket, &set);
    timeval timeout = {static_cast<long>(wait_ms / 1000), static_cast<long>((wait_ms % 1000) * 1000)};
    return lwip_select(socket + 1, writing ? NULL : &set, writing ? &set : NULL, NULL, &timeout);
}

static bool client_ready(int socket, bool writing, DWORD start)
{
    DWORD elapsed = GetTickCount() - start;
    return elapsed < CLIENT_TIMEOUT_MS && socket_ready(socket, writing, CLIENT_TIMEOUT_MS - elapsed) > 0;
}

static bool send_all(int socket, const char *buffer, size_t length, DWORD start)
{
    while (length && client_ready(socket, true, start)) {
        int sent = lwip_send(socket, buffer, length, 0);
        if (sent <= 0) {
            return false;
        }
        buffer += sent;
        length -= sent;
    }
    return length == 0;
}

static void send_reply(int socket, int status, std::string_view body)
{
    char headers[256];
    const char *extra = "";
    if (status == 401) {
        extra = "WWW-Authenticate: Bearer realm=\"xbdk-mcp\"\r\n";
    } else if (status == 405) {
        extra = "Allow: POST\r\n";
    }
    int length = snprintf(headers, sizeof(headers),
                          "HTTP/1.1 %s\r\nConnection: close\r\nCache-Control: no-store\r\n"
                          "Content-Length: %u\r\n%s%s\r\n",
                          http_status(status), (unsigned int)body.size(), extra,
                          body.size() ? "Content-Type: application/json\r\n" : "");
    DWORD start = GetTickCount();
    if (length > 0 && (size_t)length < sizeof(headers) && send_all(socket, headers, length, start)) {
        send_all(socket, body.data(), body.size(), start);
    }
}

// Bound nesting before parsing so a request cannot exceed the guest stack.
bool within_depth_limit(std::string_view body)
{
    int depth = 0;
    bool quoted = false;
    bool escaped = false;
    for (char c : body) {
        if (quoted) {
            if (escaped) {
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else if (c == '"') {
                quoted = false;
            }
        } else if (c == '"') {
            quoted = true;
        } else if (c == '[' || c == '{') {
            if (++depth > JSON_DEPTH_LIMIT) {
                return false;
            }
        } else if (c == ']' || c == '}') {
            --depth;
        }
    }
    return true;
}

void send_rpc_response(int socket, const rpc::JsonRpcResponse &response)
{
    const auto serialized = rpc::serialize_response(response);
    if (serialized && serialized->size() <= RESPONSE_LIMIT) {
        send_reply(socket, 200, *serialized);
    } else {
        send_reply(socket, 500, {});
    }
}

void send_rpc_error(int socket, int code, const std::string &message,
                    std::optional<rpc::RequestId> id = std::nullopt)
{
    rpc::ErrorObject error{};
    error.code = code;
    error.message = message;
    send_rpc_response(socket, rpc::make_error_response(id, error));
}

void dispatch(int socket, mcp::server::Server &server, std::string_view body, const char *protocol)
{
    if (!within_depth_limit(body)) {
        send_rpc_error(socket, static_cast<int>(rpc::ErrorCode::ParseError), "JSON exceeds the nesting limit");
        return;
    }
    const auto message = rpc::parse_message(body);
    if (!message) {
        send_rpc_error(socket, message.error().code, message.error().message);
        return;
    }

    mcp::server::SessionContext context;
    context.http_method = "POST";
    context.headers.emplace("mcp-protocol-version", protocol ? protocol : "2025-03-26");
    if (const auto *request = std::get_if<rpc::JsonRpcRequest>(&*message)) {
        if (const auto *id = std::get_if<std::string>(&request->id); id && id->size() > RPC_ID_LIMIT) {
            send_rpc_error(socket, static_cast<int>(rpc::ErrorCode::InvalidRequest), "Request ID is too long");
            return;
        }
        const auto response = server.handle_request(*request, context);
        if (response) {
            send_rpc_response(socket, *response);
        } else {
            send_rpc_error(socket, response.error().code, response.error().message, request->id);
        }
        return;
    }
    if (const auto *notification = std::get_if<rpc::JsonRpcNotification>(&*message)) {
        static_cast<void>(server.handle_notification(*notification, context));
    }
    send_reply(socket, 202, {});
}

} // namespace

int HttpServer::receive_request(int socket, char *&body, const char *&protocol)
{
    DWORD start = GetTickCount();
    char *buffer = request_;
    size_t received = 0;
    while (received < MCP_HTTP_HEADER_LIMIT) {
        if (!client_ready(socket, false, start)) {
            return 408;
        }
        int count = lwip_recv(socket, buffer + received, MCP_HTTP_HEADER_LIMIT - received, 0);
        if (count <= 0) {
            return 400;
        }
        received += count;
        buffer[received] = '\0';
        const std::string_view bytes(buffer, received);
        size_t delimiter = bytes.find("\r\n\r\n");
        if (bytes.substr(0, delimiter).find('\0') != std::string_view::npos) {
            return 400;
        }
        if (delimiter == std::string_view::npos) {
            continue;
        }

        char *end = buffer + delimiter;
        body = end + 4;
        end[2] = '\0';
        size_t body_length;
        int status = parse_http_request(buffer, token_, body_length, protocol);
        if (status != 200) {
            return status;
        }
        size_t length = body - buffer + body_length;
        while (received < length) {
            if (!client_ready(socket, false, start)) {
                return 408;
            }
            count = lwip_recv(socket, buffer + received, length - received, 0);
            if (count <= 0) {
                return 400;
            }
            received += count;
        }
        if (received != length || memchr(body, '\0', body_length)) {
            return 400;
        }
        buffer[length] = '\0';
        return 200;
    }
    return 431;
}

bool valid_bearer_token(std::string_view token)
{
    if (token.size() < 32 || token.size() > 128) {
        return false;
    }
    for (char c : token) {
        if (!word_character(c)) {
            return false;
        }
    }
    return true;
}

HttpServer::HttpServer(mcp::server::Server &server, const char *ip, uint16_t port, std::string_view token)
    : server_(server), token_(token)
{
    sockaddr_in address{};
    if (lwip_inet_pton(AF_INET, ip, &address.sin_addr) != 1 ||
        address.sin_addr.s_addr == INADDR_ANY || address.sin_addr.s_addr == INADDR_BROADCAST) {
        return;
    }
    address.sin_len = sizeof(address);
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    listener_ = lwip_socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener_ >= 0 &&
        (lwip_bind(listener_, reinterpret_cast<sockaddr *>(&address), sizeof(address)) < 0 ||
         lwip_listen(listener_, 2) < 0)) {
        lwip_close(listener_);
        listener_ = -1;
    }
}

HttpServer::~HttpServer()
{
    if (listener_ >= 0) {
        lwip_close(listener_);
    }
}

int HttpServer::serve(unsigned int wait_ms)
{
    int ready = socket_ready(listener_, false, wait_ms);
    if (ready <= 0) {
        return ready;
    }
    int socket = lwip_accept(listener_, nullptr, nullptr);
    if (socket < 0) {
        return -1;
    }
    unsigned long nonblocking = 1;
    if (lwip_ioctl(socket, FIONBIO, &nonblocking) == 0) {
        char *body;
        const char *protocol = nullptr;
        int status = receive_request(socket, body, protocol);
        if (status == 200) {
            try {
                dispatch(socket, server_, body, protocol);
            } catch (const std::exception &) {
                send_reply(socket, 500, {});
            }
        } else {
            send_reply(socket, status, {});
        }
    }
    lwip_close(socket);
    return 1;
}
