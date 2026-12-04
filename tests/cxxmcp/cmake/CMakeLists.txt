cmake_minimum_required(VERSION 3.24)
project(cxxmcp_smoke LANGUAGES CXX)

find_package(XBDK CONFIG REQUIRED)
find_package(cxxmcp CONFIG REQUIRED COMPONENTS server)
add_executable(cxxmcp_smoke main.cpp)
target_link_libraries(cxxmcp_smoke PRIVATE cxxmcp::server XBDK::Runtime)
xbdk_add_iso(cxxmcp-guest TARGET cxxmcp_smoke TITLE "cxxmcp smoke")
