find_package(JitterEntropy CONFIG REQUIRED)

add_executable(jitterentropy-link main.c)
target_link_libraries(jitterentropy-link PRIVATE JitterEntropy::JitterEntropy)
