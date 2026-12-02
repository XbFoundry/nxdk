find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_ttf CONFIG REQUIRED)

add_executable(sdl-ttf-link main.c)
target_link_libraries(sdl-ttf-link PRIVATE SDL3_ttf::SDL3_ttf SDL3::SDL3)
