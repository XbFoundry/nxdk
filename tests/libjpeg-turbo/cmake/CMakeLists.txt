find_package(JPEG REQUIRED)

add_executable(jpeg-link main.c)
target_link_libraries(jpeg-link PRIVATE JPEG::JPEG)
