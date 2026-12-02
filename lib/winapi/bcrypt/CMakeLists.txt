cmake_minimum_required(VERSION 3.24)
project(BCrypt LANGUAGES C)

include(GNUInstallDirs)

add_library(bcrypt STATIC bcrypt.c)
set_target_properties(bcrypt PROPERTIES PREFIX "" EXPORT_NAME BCrypt)
target_compile_features(bcrypt PRIVATE c_std_11)
target_include_directories(bcrypt PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")

install(TARGETS bcrypt EXPORT BCryptTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
install(FILES bcrypt.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(EXPORT BCryptTargets
    FILE BCryptConfig.cmake
    NAMESPACE BCrypt::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/BCrypt")
