cmake_minimum_required(VERSION 3.25)
project(cmcp-smoke LANGUAGES C)

find_package(cMCP CONFIG REQUIRED)
add_executable(cmcp-smoke main.c)
target_link_libraries(cmcp-smoke PRIVATE cMCP::Server)
