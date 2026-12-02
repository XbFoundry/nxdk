find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_image CONFIG REQUIRED)

add_executable(sdl-image-link main.c)
target_link_libraries(sdl-image-link PRIVATE SDL3_image::SDL3_image SDL3::SDL3)
