find_package(ZLIB CONFIG REQUIRED)

add_executable(zlib-package-link main.c)
target_link_libraries(zlib-package-link PRIVATE ZLIB::ZLIB)
