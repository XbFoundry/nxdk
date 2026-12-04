cmake_minimum_required(VERSION 3.25)
project(embedmcp-smoke LANGUAGES C)

find_package(EmbedMCP CONFIG REQUIRED)
add_executable(embedmcp-smoke main.c)
target_link_libraries(embedmcp-smoke PRIVATE EmbedMCP::EmbedMCP)
