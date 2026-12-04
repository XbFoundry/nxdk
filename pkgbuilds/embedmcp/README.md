# EmbedMCP for the original Xbox

Install `embedmcp` with `NXDK_PACKAGES=embedmcp`. In a CMake project, use
`find_package(EmbedMCP CONFIG REQUIRED)` and link `EmbedMCP::Server`.
Makefile projects can use `pkg-config --cflags --libs embedmcp`.

Create a server with `embed_mcp_create`, register tools or resources, and pass
complete JSON-RPC messages to `embed_mcp_dispatch`. Each message can contain up
to 32 KiB. Serialize dispatch calls to the same server. The response callback
runs synchronously and its buffer is valid only until the callback returns.
Notifications may produce no response.

The application owns networking, message framing and connection lifetime. This
package includes the protocol dispatcher and registry. The desktop transport
loop, built-in registry tools, and session storage are excluded.
The archive uses private yyjson code for numeric conversion where the SDK's
C library lacks floating-point parsing.
