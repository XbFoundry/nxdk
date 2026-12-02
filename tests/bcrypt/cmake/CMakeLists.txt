find_package(BCrypt CONFIG REQUIRED)

add_executable(bcrypt-link main.c)
target_link_libraries(bcrypt-link PRIVATE BCrypt::BCrypt)
