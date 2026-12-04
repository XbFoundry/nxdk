# cMCP for the original Xbox

Install `cmcp` with `NXDK_PACKAGES=cmcp`. In a CMake project, use
`find_package(cMCP CONFIG REQUIRED)` and link `cMCP::Server`. Makefile projects
can use `pkg-config --cflags --libs cmcp`. C++ callers can include the upstream C
headers within an `extern "C"` block.

The package provides the MCP tool, resource, and prompt server. It includes
Streamable HTTP over lwIP and supports application-defined transports through
`cmcp_transport_t`. The client and stdio transports are desktop-only.
The archive includes PCRE2 for schema patterns and uses private yyjson code
for numeric conversion where the SDK's C library lacks floating-point parsing.

Before calling `cmcp_transport_http_listen`, bring up the network with
`nxNetInit` and register an application entropy source with `nxSetEntropySource`.
Use a cryptographically secure source for network deployment since cMCP uses it
to generate session IDs. The built-in HTTP listener rejects requests carrying a
browser `Origin` header by default. It serves plain HTTP and has no authentication,
so use a trusted development network or place an authenticated proxy in front of it.
