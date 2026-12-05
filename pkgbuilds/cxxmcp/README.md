# cxxmcp for the original Xbox

Install `cxxmcp` alongside an XBDK SDK with C++ exceptions enabled. CMake
projects can call `find_package(cxxmcp CONFIG REQUIRED COMPONENTS server)`
and link `cxxmcp::server`. Makefile projects can set `NXDK_PACKAGES=cxxmcp`
and compile their C++ sources as C++17 or newer.

The package provides the MCP server, typed tool registration, JSON-RPC,
and the task processor. Use `mcp::server::ServerBuilder` with your own
transport or pass application-owned input and output streams to
`mcp::server::StdioTransport`. This lets a game reuse its existing I/O.
The Xbox package uses a private yyjson number parser for fractional JSON
and the Xbox system clock for UTC task timestamps.
