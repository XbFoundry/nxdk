find_package(lwIP CONFIG REQUIRED)

add_executable(lwip-link main.c)
target_link_libraries(lwip-link PRIVATE lwIP::lwIP)
