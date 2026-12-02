find_package(GTest CONFIG REQUIRED)

add_executable(gmock-link ../main.cpp)
target_link_libraries(gmock-link PRIVATE GTest::gmock)
