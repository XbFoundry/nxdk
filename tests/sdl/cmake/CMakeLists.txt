find_package(SDL3 CONFIG REQUIRED)

add_executable(sdl-link main.c)
target_link_libraries(sdl-link PRIVATE SDL3::SDL3)
